// PaperPitboard: start-up, the main loop, and sleep.
//
// What it writes to: the panel; its own section of the settings partition (Store);
// the clock chip's time. Never the SD card, the boot loader, the partition table,
// or the other firmware on the device.

#include <Arduino.h>
#include <HalClock.h>
#include <HalDisplay.h>
#include <HalInput.h>
#include <HalPower.h>
#include <HalSystem.h>
#include <Log.h>
#include <esp_heap_caps.h>
#include <string.h>

#include "SeasonStore.h"
#include "Settings.h"
#include "Store.h"
#include "WifiStore.h"
#include "activities/Activity.h"
#include "activities/boot_sleep/SleepScreen.h"
#include "activities/home/HomeActivity.h"
#include "activities/util/CrashActivity.h"
#include "network/NetTask.h"

static constexpr uint32_t MINUTE = 60 * 1000;
static constexpr uint32_t SYNC_EVERY = 6 * 60 * MINUTE;  // while awake
static constexpr int SYNC_AFTER_S = 3600;                // at start-up, if the last one is older
static constexpr int MOVING_REFRESH = 40;                // quick refreshes between two full ones while a replay plays
static constexpr int CRASH_LOOP = 3;

static Gfx gfx;
static uint32_t lastSync;
static int quickRefreshes;

// Back + Up held at start-up: the other firmware on the device. Checked before
// anything that could fail, so nothing here can lock the user in.
static void checkSwitchKeys() {
  input.begin();
  for (int i = 0; i < 5; i++) {  // a steady hold
    if (!input.isHeldNow(Key::Back) || !input.isHeldNow(Key::Up)) return;
    delay(10);
  }
  if (HalSystem::switchToOther()) HalSystem::restart();
}

[[noreturn]] static void goToSleep() {
  power.saving(false);
  SleepScreen::draw(gfx);
  display.show(true);
  display.sleep();
  power.deepSleep(SleepScreen::validForS());
}

static void drawTop() {
  Activity& a = activities.top();
  [[maybe_unused]] const uint32_t t0 = millis();
  gfx.clear(Color::White);
  a.draw(gfx);
  [[maybe_unused]] const uint32_t t1 = millis();
  const int most = a.moving() ? MOVING_REFRESH : settings.refreshEvery();
  const bool full = ++quickRefreshes >= most;
  if (full) quickRefreshes = 0;
  display.show(full);
  LOG_INF("DRW", "%s: %u ms, %s refresh %u ms", a.name(), static_cast<unsigned>(t1 - t0), full ? "full" : "quick",
          static_cast<unsigned>(millis() - t1));
}

void setup() {
  power.begin();
  checkSwitchKeys();
  HalSystem::begin();
  HalSystem::beginLog();
  LOG_INF("SYS", "PaperPitboard %s, heap %u", HalSystem::version(), static_cast<unsigned>(HalSystem::freeHeap()));
  if (!display.begin()) {
    LOG_ERR("SYS", "no memory for the picture");
    HalSystem::restart();
  }
  gfx.begin(display.frameBuffer(), display.panelWidth(), display.panelHeight());
  Store::begin();
  halClock.begin();
  settings.load();
  seasonStore.load();
  // Past midnight: only the countdown on the sleep screen changes.
  if (power.wakeReason() == HalPower::Wake::Timer) goToSleep();
  wifiStore.load();
  netTask.begin();

  openActivity<HomeActivity>();
  activities.apply();
  const bool crashed = HalSystem::crash().happened;
  if (crashed) {
    LOG_ERR("SYS", "crash %d in a row: %s, screen %s, pc %08x", HalSystem::crash().inARow, HalSystem::crash().reason,
            HalSystem::crash().screen, static_cast<unsigned>(HalSystem::crash().pc));
    openActivity<CrashActivity>();
    activities.apply();
  }
  quickRefreshes = 1000;  // the first picture with a full refresh
  drawTop();
  input.start();

  const time_t now = HalClock::now();
  if (HalSystem::crash().inARow < CRASH_LOOP && (!now || now - Store::getInt("lastSync") > SYNC_AFTER_S))
    netTask.sync();
  lastSync = millis();
}

// Sends the device to sleep: the power key, or nothing pressed for a while.
static void checkSleep(uint32_t now) {
  static bool released = false;  // the press that woke it doesn't count
  static uint32_t since = 0;
  if (!input.held(Key::Power)) {
    released = true;
    since = 0;
  } else if (released) {
    if (!since) since = now;
    if (now - since > 100) goToSleep();
  }

  static uint32_t lastBusy = 0;
  if (activities.top().preventAutoSleep() || netTask.busy()) lastBusy = now;
  const uint32_t limit = settings.sleepMinutes() * MINUTE;
  if (limit && now - input.lastPressMs() > limit && now - lastBusy > MINUTE) goToSleep();
}

#ifdef ENABLE_SERIAL_LOG
// Development builds can be used from the computer: b c l r u d are the keys, s sleeps,
// h prints the free memory.
static void readSerialKeys() {
  static const char KEYS[] = "bclrud";
  for (int c; (c = Serial.read()) >= 0;) {
    if (const char* at = c ? strchr(KEYS, c) : nullptr) input.press(static_cast<Key>(at - KEYS));
    if (c == 's') goToSleep();
    if (c == 'h')
      LOG_INF("SYS", "heap %u, lowest %u, largest block %u", static_cast<unsigned>(HalSystem::freeHeap()),
              static_cast<unsigned>(HalSystem::lowestHeap()),
              static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
  }
}
#endif

void loop() {
  uint32_t now = millis();
#ifdef ENABLE_SERIAL_LOG
  readSerialKeys();
#endif
  checkSleep(now);
  bool draw = false;

  // Every press since the last pass, so quick presses add up. After one that opens
  // another screen, the rest was meant for the old one.
  for (Key k; (k = input.next()) != Key::None;) {
    activities.top().onKey(k);
    draw = true;
    if (activities.apply()) {
      input.flush();
      break;
    }
  }
  char zone[40];
  if (netTask.takeTimeZone(zone)) {
    settings.setTimeZone(zone);
    draw = true;
  }
  if (seasonStore.poll()) draw = true;
  if (activities.top().tick(now)) draw = true;
  if (activities.apply()) {
    input.flush();
    draw = true;
  }
  if (now - lastSync > SYNC_EVERY) {
    lastSync = now;
    netTask.sync();
  }
  if (draw) {
    power.saving(false);
    drawTop();
    return;
  }

  static bool steady = false;
  if (!steady && now > MINUTE) {
    steady = true;
    HalSystem::runningWell();
  }
  const bool idle =
      now - input.lastPressMs() > 3000 && !activities.top().moving() && !netTask.busy() && !netTask.online();
  power.saving(idle);
  delay(idle ? 50 : 25);
}
