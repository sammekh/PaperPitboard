#include "HalSystem.h"

#include <Arduino.h>
#include <Log.h>
#include <esp_app_desc.h>
#include <esp_attr.h>
#include <esp_idf_version.h>
#include <esp_mac.h>
#include <esp_ota_ops.h>
#include <esp_private/panic_internal.h>
#include <esp_random.h>
#include <esp_system.h>
#include <riscv/rvruntime-frames.h>
#include <stdarg.h>
#include <string.h>

// Arduino would otherwise mark the firmware as good in the boot data at every start.
extern "C" bool verifyRollbackLater() { return true; }

// The label of this firmware, near its beginning: scripts/install.py recognises it by
// that. The framework's own would have the name of the folder it was built in.
extern "C" const __attribute__((section(".rodata_desc"), used)) esp_app_desc_t esp_app_desc = {
    .magic_word = ESP_APP_DESC_MAGIC_WORD,
    .secure_version = 0,
    .reserv1 = {},
    .version = PAPERPITBOARD_VERSION,
    .project_name = "PaperPitboard",
    .time = "",
    .date = "",
    .idf_ver = "v" __XSTRING(ESP_IDF_VERSION_MAJOR) "." __XSTRING(ESP_IDF_VERSION_MINOR),
    .app_elf_sha256 = {},
    .min_efuse_blk_rev_full = CONFIG_ESP_EFUSE_BLOCK_REV_MIN_FULL,
    .max_efuse_blk_rev_full = CONFIG_ESP_EFUSE_BLOCK_REV_MAX_FULL,
    .mmu_page_size = 31 - __builtin_clz(CONFIG_MMU_PAGE_SIZE),
    .reserv3 = {},
    .reserv2 = {},
};

#ifdef ENABLE_SERIAL_LOG
// All output goes through Serial: printf would write to the same USB port beside it, and
// they lose each other's bytes. It never waits for the computer: a line that doesn't
// fit is lost.
void logPrint(const char* format, ...) {
  char line[200];
  va_list args;
  va_start(args, format);
  int n = vsnprintf(line, sizeof line, format, args);
  va_end(args);
  if (n >= static_cast<int>(sizeof line)) {
    n = sizeof line - 1;
    line[n - 1] = '\n';
  }
  if (n > 0) Serial.write(reinterpret_cast<const uint8_t*>(line), n);
}
#endif

void HalSystem::beginLog() {
#ifdef ENABLE_SERIAL_LOG
  Serial.setTxBufferSize(2048);
  Serial.setTxTimeoutMs(0);
  Serial.begin(115200);
#endif
}

// ---------------------------------------------------------------- crashes

// This memory keeps its content through a restart, but starts with garbage: the
// marker tells whether it holds a report.
static constexpr uint32_t MARK = 0x50424352;  // "PBCR"
RTC_NOINIT_ATTR static uint32_t mark;
RTC_NOINIT_ATTR static char savedReason[96];
RTC_NOINIT_ATTR static char savedScreen[16];
RTC_NOINIT_ATTR static uint32_t savedPc, savedRa;
RTC_NOINIT_ATTR static uint32_t countMark;
RTC_NOINIT_ATTR static int savedCount;

static HalSystem::Crash last;
static char lastReason[96], lastScreen[16];

extern "C" {

void __real_panic_abort(const char* details);
void IRAM_ATTR __wrap_panic_abort(const char* details) {
  // Only code that runs without the flash is allowed here, so no strncpy.
  int i = 0;
  if (details)
    for (; i < static_cast<int>(sizeof savedReason) - 1 && details[i]; i++) savedReason[i] = details[i];
  savedReason[i] = '\0';
  mark = MARK;
  __real_panic_abort(details);
}

void __real_panic_print_backtrace(const void* frame, int core);
void IRAM_ATTR __wrap_panic_print_backtrace(const void* frame, int core) {
  if (frame) {
    const auto* f = static_cast<const RvExcFrame*>(frame);
    savedPc = f->mepc;
    savedRa = f->ra;
    if (mark != MARK) savedReason[0] = '\0';
    mark = MARK;
  }
  __real_panic_print_backtrace(frame, core);
}
}

void HalSystem::begin() {
  const esp_reset_reason_t why = esp_reset_reason();
  const bool watchdog = why == ESP_RST_INT_WDT || why == ESP_RST_TASK_WDT || why == ESP_RST_WDT;
  if (countMark != MARK || why == ESP_RST_POWERON) {
    countMark = MARK;
    savedCount = 0;
  }
  last = {};
  if (why == ESP_RST_PANIC || why == ESP_RST_CPU_LOCKUP || watchdog) {
    const bool known = mark == MARK;
    last.happened = true;
    savedReason[sizeof savedReason - 1] = savedScreen[sizeof savedScreen - 1] = '\0';
    strcpy(lastReason, known && savedReason[0] ? savedReason
                       : watchdog              ? "The program hung (watchdog)"
                                               : "Program error");
    if (known) strcpy(lastScreen, savedScreen);
    last.pc = known ? savedPc : 0;
    last.ra = known ? savedRa : 0;
    last.inARow = ++savedCount;
  }
  last.reason = lastReason;
  last.screen = lastScreen;
  mark = 0;
  savedPc = savedRa = 0;
  savedScreen[0] = '\0';
}

const HalSystem::Crash& HalSystem::crash() { return last; }

void HalSystem::noteScreen(const char* name) {
  strncpy(savedScreen, name, sizeof savedScreen - 1);
  savedScreen[sizeof savedScreen - 1] = '\0';
}

void HalSystem::runningWell() { savedCount = 0; }

// ---------------------------------------------------------------- the other firmware

bool HalSystem::switchToOther() {
  const esp_partition_t* other = esp_ota_get_next_update_partition(nullptr);
  esp_app_desc_t about;
  if (!other || other == esp_ota_get_running_partition() ||
      esp_ota_get_partition_description(other, &about) != ESP_OK) {
    LOG_ERR("SYS", "no other firmware here");
    return false;
  }
  LOG_INF("SYS", "switching to %s (%s)", other->label, about.project_name);
  return esp_ota_set_boot_partition(other) == ESP_OK;
}

void HalSystem::restart() { esp_restart(); }

uint32_t HalSystem::freeHeap() { return esp_get_free_heap_size(); }
uint32_t HalSystem::lowestHeap() { return esp_get_minimum_free_heap_size(); }
uint32_t HalSystem::random() { return esp_random(); }
void HalSystem::chipId(uint8_t (&id)[6]) { esp_efuse_mac_get_default(id); }
const char* HalSystem::version() { return PAPERPITBOARD_VERSION; }
