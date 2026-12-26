#include "HalPower.h"

#include <Arduino.h>
#include <BatteryMonitor.h>
#include <BoardConfig.h>
#include <Log.h>
#include <PowerManager.h>
#include <driver/gpio.h>
#include <driver/usb_serial_jtag.h>
#include <esp_sleep.h>

HalPower power;

static constexpr gpio_num_t SD_CS = GPIO_NUM_12, SD_POWER = GPIO_NUM_13, PANEL_RST = GPIO_NUM_5;
static constexpr uint32_t FAST_MHZ = 160, SLOW_MHZ = 10;

void HalPower::begin() {
  // Pads latched for deep sleep stay latched after waking.
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis(PANEL_RST);
  gpio_hold_dis(SD_POWER);
  BoardConfig::selectDevice(BoardConfig::Board::XteinkX3);
  // The SD card shares the panel's bus: powered, but never selected.
  gpio_config_t out = {};
  out.pin_bit_mask = 1ULL << SD_CS | 1ULL << SD_POWER;
  out.mode = GPIO_MODE_OUTPUT;
  gpio_config(&out);
  gpio_set_level(SD_CS, 1);
  gpio_set_level(SD_POWER, 1);

  const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  wake = cause == ESP_SLEEP_WAKEUP_TIMER ? Wake::Timer : cause == ESP_SLEEP_WAKEUP_GPIO ? Wake::PowerKey : Wake::Start;
}

int HalPower::battery() {
  static BatteryMonitor monitor;
  uint16_t percent = 0;
  return monitor.readPercentageChecked(percent) ? percent : -1;
}

void HalPower::saving(bool on) {
  if (on && usb_serial_jtag_is_connected()) on = false;
  if (on == slow) return;
  if (setCpuFrequencyMhz(on ? SLOW_MHZ : FAST_MHZ)) slow = on;
}

void HalPower::deepSleep(uint32_t wakeAfterS) {
  LOG_INF("PWR", "sleeping, timer %u s", static_cast<unsigned>(wakeAfterS));
  freeink::PowerManager::waitForPowerButtonRelease();
  delay(100);
  freeink::PowerManager::powerDownRailsForSleep();
  if (wakeAfterS) esp_sleep_enable_timer_wakeup(wakeAfterS * 1000000ULL);
  freeink::PowerManager::deepSleepUntilPowerButton();
}
