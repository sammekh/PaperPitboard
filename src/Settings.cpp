#include "Settings.h"

#include <Log.h>
#include <Text.h>
#include <TimeZones.h>
#include <stdlib.h>
#include <time.h>

#include "Store.h"

Settings settings;

static constexpr const char* const ON_OFF[] = {"Off", "On"};
static constexpr const char* const HOURS[] = {"24 hours", "12 hours"};
static constexpr const char* const SLEEP_SCREENS[] = {"Countdown, black", "Countdown, white", "Empty"};
static constexpr const char* const SLEEP_AFTER[] = {"1 minute",   "3 minutes",  "5 minutes", "10 minutes",
                                                    "15 minutes", "30 minutes", "Never"};
static constexpr uint8_t SLEEP_MINUTES[] = {1, 3, 5, 10, 15, 30, 0};
static constexpr const char* const REFRESH[] = {"Every 5 changes", "Every 10 changes", "Every 15 changes",
                                                "Every 30 changes"};
static constexpr uint8_t REFRESH_EVERY[] = {5, 10, 15, 30};
// How long a race of 90 minutes takes at each RATE: that says more than "10 times".
static constexpr const char* const REPLAY_LENGTH[] = {"About 18 min", "About 9 min", "About 5 min", "About 3 min"};
static constexpr uint8_t RATE[] = {5, 10, 20, 30};
static_assert(sizeof SLEEP_AFTER / sizeof SLEEP_AFTER[0] == sizeof SLEEP_MINUTES);
static_assert(sizeof REFRESH / sizeof REFRESH[0] == sizeof REFRESH_EVERY);
static_assert(sizeof REPLAY_LENGTH / sizeof REPLAY_LENGTH[0] == sizeof RATE);

template <uint8_t N>
static constexpr SettingInfo choice(SettingTab tab, const char* name, const char* key, uint8_t Settings::* field,
                                    const char* const (&labels)[N]) {
  return {tab, name, SettingInfo::Kind::Choice, key, field, labels, N, SettingInfo::Opens::None};
}
static constexpr SettingInfo screen(SettingTab tab, const char* name, SettingInfo::Opens opens) {
  return {tab, name, SettingInfo::Kind::Screen, nullptr, nullptr, nullptr, 0, opens};
}

using Tab = SettingTab;
using Opens = SettingInfo::Opens;
const SettingInfo SETTINGS[] = {
    screen(Tab::General, "Time zone", Opens::TimeZone),
    choice(Tab::General, "Clock", "clock12", &Settings::clock12, HOURS),
    screen(Tab::General, "About", Opens::About),

    choice(Tab::Display, "Sleep screen", "sleepScreen", &Settings::sleepScreen, SLEEP_SCREENS),
    choice(Tab::Display, "Sleep after", "sleepAfter", &Settings::sleepAfter, SLEEP_AFTER),
    choice(Tab::Display, "Battery level", "showBattery", &Settings::showBattery, ON_OFF),
    choice(Tab::Display, "Full refresh", "fullRefresh", &Settings::fullRefresh, REFRESH),

    choice(Tab::Replay, "Replay length", "replaySpeed", &Settings::replaySpeed, REPLAY_LENGTH),
    choice(Tab::Replay, "Flags", "flags", &Settings::flags, ON_OFF),

    screen(Tab::Network, "Wi-Fi networks", Opens::Networks),
    screen(Tab::Network, "Set up with a phone", Opens::PhoneSetup),
    screen(Tab::Network, "Sync now", Opens::SyncNow),
};
const int SETTINGS_COUNT = sizeof SETTINGS / sizeof SETTINGS[0];

int Settings::sleepMinutes() const { return SLEEP_MINUTES[sleepAfter]; }
int Settings::refreshEvery() const { return REFRESH_EVERY[fullRefresh]; }
int Settings::replayRate() const { return RATE[replaySpeed]; }

void Settings::load() {
  for (const SettingInfo& s : SETTINGS) {
    uint8_t v;
    if (s.kind == SettingInfo::Kind::Choice && Store::getByte(s.key, v) && v < s.count) this->*s.field = v;
  }
  char name[sizeof timeZone];
  if (Store::getText("timeZone", name, sizeof name) && timeZoneIndex(name) >= 0) copyText(timeZone, name);
  applyTimeZone();
}

void changeSetting(const SettingInfo& s) {
  uint8_t& v = settings.*s.field;
  v = static_cast<uint8_t>((v + 1) % s.count);
  Store::setByte(s.key, v);
}

void Settings::applyTimeZone() const {
  const int i = timeZoneIndex(timeZone);
  setenv("TZ", i >= 0 ? TIME_ZONES[i].rule : "UTC0", 1);
  tzset();
  LOG_INF("SET", "time zone %s", timeZone);
}

void Settings::setTimeZone(const char* name) {
  if (timeZoneIndex(name) < 0) return;
  copyText(timeZone, name);
  Store::setText("timeZone", timeZone);
  applyTimeZone();
}
