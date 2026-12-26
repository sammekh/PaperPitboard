#include "HttpSource.h"

#include <HalSystem.h>
#include <Log.h>
#include <esp_crt_bundle.h>
#include <esp_heap_caps.h>
#include <esp_http_client.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <lwip/netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// Limits: OpenF1 3 requests a second and 30 a minute, Jolpica-F1 4 a second and 500 an hour.
const HttpSource::Service OPENF1 = {"https://api.openf1.org/v1/", "csv=true", 400};
const HttpSource::Service JOLPICA = {"https://api.jolpi.ca/ergast/f1/", nullptr, 300};

static constexpr int CUT_OFF = -2;
HttpSource* HttpSource::open;

int HttpSource::onEvent(void* event) {
  const auto* e = static_cast<esp_http_client_event_t*>(event);
  if (e->event_id == HTTP_EVENT_ON_HEADER && strcasecmp(e->header_key, "Retry-After") == 0)
    static_cast<HttpSource*>(e->user_data)->retryAfter = atoi(e->header_value);
  return ESP_OK;
}

void HttpSource::close() {
  if (!client) return;
  esp_http_client_cleanup(static_cast<esp_http_client_handle_t>(client));
  client = nullptr;
  connected = false;
  if (open == this) open = nullptr;
}

int HttpSource::once(const char* url, ByteSink& sink) {
  if (!client) {
    if (open) open->close();
    esp_http_client_config_t cfg = {};
    cfg.url = url;
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    cfg.timeout_ms = 20000;
    cfg.user_agent = "PaperPitboard/" PAPERPITBOARD_VERSION;
    cfg.buffer_size = 1536;
    cfg.keep_alive_enable = true;
    cfg.event_handler = [](esp_http_client_event_t* e) { return static_cast<esp_err_t>(onEvent(e)); };
    cfg.user_data = this;
    client = esp_http_client_init(&cfg);
    if (!client) return -1;
    open = this;
  }
  const auto h = static_cast<esp_http_client_handle_t>(client);
  for (int attempt = 0; attempt < 2; attempt++) {
    const bool reused = connected;
    int status = -1;
    retryAfter = 0;
    esp_http_client_set_url(h, url);
    if (esp_http_client_open(h, 0) == ESP_OK && esp_http_client_fetch_headers(h) >= 0) {
      status = esp_http_client_get_status_code(h);
      sink.restart();
      char buf[512];
      int n;
      while ((n = esp_http_client_read(h, buf, sizeof buf)) > 0)  // to the end, or the connection can't be used again
        if (status == 200) sink.feed(buf, n);
      if (status == 200 && (n < 0 || !esp_http_client_is_complete_data_received(h) || !sink.finish())) status = CUT_OFF;
    }
    connected = status == 200 || status == 404 || status == 429;
    if (!connected) esp_http_client_close(h);
    if (status > 0 || !reused) return status;
    // The service had closed the idle connection: once more on a new one.
  }
  return -1;
}

bool HttpSource::wait(int seconds, bool busy) {
  if (busy) progress.pause(seconds);
  for (int k = 0; k < seconds * 5 && !progress.stopped(); k++) vTaskDelay(pdMS_TO_TICKS(200));
  if (busy) progress.pause(0);
  return !progress.stopped();
}

Problem HttpSource::whyNoAnswer() const {
  if (heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) < 20 * 1024) return Problem::OutOfMemory;
  char host[40];
  snprintf(host, sizeof host, "%s", service.base + strlen("https://"));
  *strchr(host, '/') = '\0';
  addrinfo* found = nullptr;
  const bool known = getaddrinfo(host, "443", nullptr, &found) == 0 && found;
  if (found) freeaddrinfo(found);
  return known ? Problem::ServiceDown : Problem::NoInternet;
}

Problem HttpSource::get(const char* path, ByteSink& sink) {
  char url[160];
  snprintf(url, sizeof url, service.extra ? "%s%s%s%s" : "%s%s", service.base, path, strchr(path, '?') ? "&" : "?",
           service.extra);
  int busy = 0, failed = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(service.gapMs));
    if (progress.stopped()) return Problem::Cancelled;
    const int status = once(url, sink);
    LOG_INF("NET", "%s: %d, heap %u, lowest %u", path, status, static_cast<unsigned>(HalSystem::freeHeap()),
            static_cast<unsigned>(HalSystem::lowestHeap()));
    if (status == 200) return Problem::None;
    if (status == 404) return Problem::NotFound;
    if (status == 401 || status == 403) return Problem::LiveSession;
    if (status == 429) {
      if (++busy > 4) return Problem::Busy;
      if (!wait(retryAfter >= 5 && retryAfter <= 90 ? retryAfter + 1 : 31, true)) return Problem::Cancelled;
      continue;
    }
    if (++failed > 2) return status == CUT_OFF ? Problem::BadAnswer : status < 0 ? whyNoAnswer() : Problem::ServiceDown;
    if (!wait(failed * 2, false)) return Problem::Cancelled;
  }
}
