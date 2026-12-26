// The settings partition (NVS) is shared with the other firmware on the device,
// so that switching back to it works. This makes sure of it: only our own
// namespace can be opened for writing, and the partition can't be wiped as a
// whole, not even by the Arduino core. Linked in with -Wl,--wrap (platformio.ini).
#include <string.h>

#include "esp_partition.h"
#include "nvs.h"

static int allowed(const char* ns, nvs_open_mode_t mode) {
  return mode == NVS_READONLY || (ns && strcmp(ns, "pitboard") == 0);
}

esp_err_t __real_nvs_open(const char* ns, nvs_open_mode_t mode, nvs_handle_t* h);
esp_err_t __wrap_nvs_open(const char* ns, nvs_open_mode_t mode, nvs_handle_t* h) {
  return allowed(ns, mode) ? __real_nvs_open(ns, mode, h) : ESP_ERR_NVS_READ_ONLY;
}

esp_err_t __real_nvs_open_from_partition(const char* part, const char* ns, nvs_open_mode_t mode, nvs_handle_t* h);
esp_err_t __wrap_nvs_open_from_partition(const char* part, const char* ns, nvs_open_mode_t mode, nvs_handle_t* h) {
  return allowed(ns, mode) ? __real_nvs_open_from_partition(part, ns, mode, h) : ESP_ERR_NVS_READ_ONLY;
}

esp_err_t __real_esp_partition_erase_range(const esp_partition_t* p, size_t off, size_t size);
esp_err_t __wrap_esp_partition_erase_range(const esp_partition_t* p, size_t off, size_t size) {
  // NVS itself erases one 4 KB page at a time; more than that is a wipe.
  if (p && p->type == ESP_PARTITION_TYPE_DATA && p->subtype == ESP_PARTITION_SUBTYPE_DATA_NVS && size > 4096)
    return ESP_ERR_NOT_ALLOWED;
  return __real_esp_partition_erase_range(p, off, size);
}
