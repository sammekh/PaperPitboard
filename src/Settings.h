#pragma once

#include <stdint.h>

// What the user can choose. The table in Settings.cpp drives everything: the
// settings screens, loading and saving. To add a setting, add a field here and a
// row there (docs/contributing/architecture.md).

enum class SleepStyle : uint8_t { CountdownDark, CountdownLight, Blank };

struct Settings {
  uint8_t clock12 = 0;      // 0: 24 hours
  uint8_t sleepScreen = 0;  // SleepStyle
  uint8_t sleepAfter = 3;   // index into sleepMinutes()
  uint8_t showBattery = 1;
  uint8_t fullRefresh = 2;  // index into refreshEvery()
  uint8_t replaySpeed = 1;  // index into replayRate()
  uint8_t flags = 1;
  char timeZone[40] = "UTC";

  int sleepMinutes() const;  // 0: never
  int refreshEvery() const;  // a full refresh after this many quick ones
  int replayRate() const;    // race seconds per second

  void load();
  void applyTimeZone() const;
  void setTimeZone(const char* name);  // saved and applied; unknown names are ignored
};

extern Settings settings;

enum class SettingTab : uint8_t { General, Display, Replay, Network, Count };

struct SettingInfo {
  enum class Kind : uint8_t {
    Choice,  // Confirm goes to the next label
    Screen,  // Confirm opens a screen
  };
  enum class Opens : uint8_t { None, TimeZone, About, Networks, PhoneSetup, SyncNow };

  SettingTab tab;
  const char* name;
  Kind kind;
  const char* key;            // Choice: under which it is saved (at most 15 characters)
  uint8_t Settings::* field;  // Choice
  const char* const* labels;  // Choice
  uint8_t count;              // Choice: how many labels
  Opens opens;                // Screen
};

extern const SettingInfo SETTINGS[];
extern const int SETTINGS_COUNT;

void changeSetting(const SettingInfo& s);  // to the next choice, and saves it
