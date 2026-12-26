#include "Store.h"

#include <Log.h>
#include <nvs.h>
#include <nvs_flash.h>
#include <stdlib.h>
#include <string.h>

static constexpr const char* SECTION = "pitboard";  // the only one lib/hal/NvsGuard.c lets through
static bool ready;

namespace {

class Open {
 public:
  explicit Open(nvs_open_mode_t mode) : mode(mode), ok(ready && nvs_open(SECTION, mode, &h) == ESP_OK) {}
  ~Open() {
    if (!ok) return;
    if (mode == NVS_READWRITE) nvs_commit(h);
    nvs_close(h);
  }
  explicit operator bool() const { return ok; }
  nvs_handle_t h = 0;

 private:
  nvs_open_mode_t mode;
  bool ok;
};

// The other firmware needs room for its settings too.
bool roomFor(size_t bytes) {
  nvs_stats_t s;
  if (nvs_get_stats(nullptr, &s) != ESP_OK) return false;
  return s.available_entries > bytes / 32 + 40;
}

void check(const char* key, esp_err_t e) {
  if (e != ESP_OK) LOG_ERR("STO", "%s not saved: %s", key, esp_err_to_name(e));
}

}  // namespace

void Store::begin() {
  // Never nvs_flash_erase(): the partition holds the other firmware's settings.
  const esp_err_t e = nvs_flash_init();
  ready = e == ESP_OK;
  if (!ready) LOG_ERR("STO", "settings can't be opened as they are: %s", esp_err_to_name(e));
  nvs_stats_t s;
  if (ready && nvs_get_stats(nullptr, &s) == ESP_OK)
    LOG_INF("STO", "entries used %u, free %u", static_cast<unsigned>(s.used_entries),
            static_cast<unsigned>(s.available_entries));
}

bool Store::works() { return ready; }

bool Store::getByte(const char* key, uint8_t& v) {
  const Open o(NVS_READONLY);
  return o && nvs_get_u8(o.h, key, &v) == ESP_OK;
}

void Store::setByte(const char* key, uint8_t v) {
  const Open o(NVS_READWRITE);
  if (o) check(key, nvs_set_u8(o.h, key, v));
}

int64_t Store::getInt(const char* key) {
  int64_t v = 0;
  const Open o(NVS_READONLY);
  if (o) nvs_get_i64(o.h, key, &v);
  return v;
}

void Store::setInt(const char* key, int64_t v) {
  const Open o(NVS_READWRITE);
  if (o) check(key, nvs_set_i64(o.h, key, v));
}

bool Store::getText(const char* key, char* out, size_t size) {
  const Open o(NVS_READONLY);
  return o && nvs_get_str(o.h, key, out, &size) == ESP_OK;
}

void Store::setText(const char* key, const char* v) {
  const Open o(NVS_READWRITE);
  if (o) check(key, nvs_set_str(o.h, key, v));
}

size_t Store::getBlob(const char* key, void* out, size_t size) {
  const Open o(NVS_READONLY);
  return o && nvs_get_blob(o.h, key, out, &size) == ESP_OK ? size : 0;
}

void Store::setBlob(const char* key, const void* data, size_t size) {
  if (void* old = malloc(size)) {
    const bool same = getBlob(key, old, size) == size && memcmp(old, data, size) == 0;
    free(old);
    if (same) return;
  }
  const Open o(NVS_READWRITE);
  if (!o) return;
  if (!roomFor(size)) {
    LOG_ERR("STO", "no room for %s", key);
    return;
  }
  check(key, nvs_set_blob(o.h, key, data, size));
}
