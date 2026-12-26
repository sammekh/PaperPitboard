#include "SetupPortal.h"

#include <JsonScanner.h>
#include <Log.h>
#include <Text.h>
#include <esp_http_server.h>
#include <esp_netif.h>
// After esp_netif.h, whose types it needs.
#include <dns_server.h>
#include <string.h>

#include <algorithm>
#include <string>

#include "NetTask.h"

// setup.html, put into the firmware by board_build.embed_txtfiles.
extern const char PAGE[] asm("_binary_setup_html_start");
extern const char PAGE_END[] asm("_binary_setup_html_end");

// Adds s as a JSON string. Network names are free text: control characters become spaces.
static void quote(std::string& out, const char* s) {
  out += '"';
  for (; *s; s++) {
    if (*s == '"' || *s == '\\') out += '\\';
    out += static_cast<unsigned char>(*s) < ' ' ? ' ' : *s;
  }
  out += '"';
}

static esp_err_t sendJson(httpd_req_t* req, const std::string& s) {
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  return httpd_resp_send(req, s.data(), s.size());
}

static esp_err_t onPage(httpd_req_t* req) {
  httpd_resp_set_type(req, "text/html");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  return httpd_resp_send(req, PAGE, PAGE_END - PAGE);
}

static esp_err_t onNetworks(httpd_req_t* req) {
  static NetTask::Found f[NetTask::MAX_FOUND];  // the server has only one task
  const int n = netTask.found(f);
  std::string s = "[";
  for (int i = 0; i < n; i++) {
    s += i ? ",{\"name\":" : "{\"name\":";
    quote(s, f[i].name);
    s += f[i].open ? ",\"open\":true}" : ",\"open\":false}";
  }
  s += "]";
  return sendJson(req, s);
}

static esp_err_t onStatus(httpd_req_t* req) {
  using State = NetTask::State;
  const NetTask::Status st = netTask.status();
  std::string s = "{\"state\":";
  quote(s, st.state == State::SetupTrying   ? "trying"
           : st.state == State::SetupFailed ? "failed"
           : st.state == State::SetupDone   ? "done"
                                            : "idle");
  s += ",\"text\":";
  quote(s, st.state == State::SetupFailed ? textOf(st.problem).what : "");
  s += "}";
  return sendJson(req, s);
}

namespace {
class Answers : public JsonScanner {
 public:
  char name[33] = "", password[65] = "", zone[40] = "";

 protected:
  void onValue(const char* key, const char* v) override {
    if (strcmp(key, "name") == 0) copyText(name, v);
    if (strcmp(key, "password") == 0) copyText(password, v);
    if (strcmp(key, "timeZone") == 0) copyText(zone, v);
  }
};
}  // namespace

static esp_err_t onSave(httpd_req_t* req) {
  Answers a;
  a.restart();
  char buf[128];
  for (size_t left = std::min<size_t>(req->content_len, 1024); left > 0;) {
    const int n = httpd_req_recv(req, buf, std::min(left, sizeof buf));
    if (n <= 0) return ESP_FAIL;
    a.feed(buf, n);
    left -= n;
  }
  if (!a.finish() || !a.name[0]) {
    httpd_resp_set_status(req, "400 Bad Request");
    return httpd_resp_sendstr(req, "missing fields");
  }
  netTask.pageSent(a.name, a.password, a.zone);
  return httpd_resp_sendstr(req, "ok");
}

static esp_err_t onScan(httpd_req_t* req) {
  netTask.pageWantsScan();
  return httpd_resp_sendstr(req, "ok");
}

// Everything else, the phone's "am I online?" checks too, is sent to the page:
// that makes the phone open it by itself.
static esp_err_t onOther(httpd_req_t* req, httpd_err_code_t) {
  httpd_resp_set_status(req, "302 Found");
  httpd_resp_set_hdr(req, "Location", "http://192.168.4.1/");
  return httpd_resp_sendstr(req, "Redirect to setup");  // iPhones need a body
}

void SetupPortal::start() {
  auto* netif = static_cast<esp_netif_t*>(ap);
  esp_netif_dhcps_stop(netif);
  static char uri[] = "http://192.168.4.1";
  esp_netif_dhcps_option(netif, ESP_NETIF_OP_SET, ESP_NETIF_CAPTIVEPORTAL_URI, uri, strlen(uri));
  esp_netif_dhcps_start(netif);
  dns_server_config_t names = {};
  names.num_of_entries = 1;
  names.item[0].name = "*";
  names.item[0].if_key = "WIFI_AP_DEF";
  dns = start_dns_server(&names);

  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.lru_purge_enable = true;
  cfg.stack_size = 6144;
  httpd_handle_t h = nullptr;
  if (httpd_start(&h, &cfg) != ESP_OK) {
    LOG_ERR("POR", "no web server");
    return;
  }
  server = h;
  const auto handle = [h](const char* path, httpd_method_t method, esp_err_t (*f)(httpd_req_t*)) {
    httpd_uri_t u = {};
    u.uri = path;
    u.method = method;
    u.handler = f;
    httpd_register_uri_handler(h, &u);
  };
  handle("/", HTTP_GET, onPage);
  handle("/networks", HTTP_GET, onNetworks);
  handle("/status", HTTP_GET, onStatus);
  handle("/save", HTTP_POST, onSave);
  handle("/scan", HTTP_POST, onScan);
  httpd_register_err_handler(h, HTTPD_404_NOT_FOUND, onOther);
}

void SetupPortal::stop() {
  if (server) httpd_stop(static_cast<httpd_handle_t>(server));
  if (dns) stop_dns_server(static_cast<dns_server_handle_t>(dns));
  server = dns = nullptr;
}
