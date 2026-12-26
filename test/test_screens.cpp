// The screens: what the keys do, and pictures of them. run.py compares each picture
// with the one in test/images.
#include <SeasonFetcher.h>
#include <Tracks.h>
#include <string.h>

#include "SeasonStore.h"
#include "Settings.h"
#include "Store.h"
#include "WifiStore.h"
#include "activities/boot_sleep/SleepScreen.h"
#include "activities/settings/AboutActivity.h"
#include "activities/util/CrashActivity.h"
#include "network/NetTask.h"
#include "network/RaceLoader.h"
#include "support/Check.h"
#include "support/Example.h"
#include "support/FakeDevice.h"

using fake::press;

extern std::string pictureFolder;

static void picture(const char* name) {
  fake::draw();
  CHECK(fake::save(pictureFolder + "/" + name + ".pbm"));
}

static std::string screen() { return activities.top().name(); }

static void begin(bool withWifi = true) {
  fake::reset();
  example::addOpenF1(fake::openF1);
  example::addJolpica(fake::jolpica);
  example::addCalendar(fake::openF1, 2027);
  example::addStandings(fake::jolpica, 2026, 24);
  fake::start();
  if (withWifi) wifiStore.save("Pit Lane", "chequered flag");
  netTask.sync();
  fake::drain();
}

static void pressTimes(Key k, int n) {
  while (n-- > 0) press(k);
}

TEST(HomeAndItsScreens) {
  begin();
  CHECK_TEXT(screen(), "Home");
  picture("home");
  press(Key::Back);
  CHECK_TEXT(screen(), "Weekend");
  picture("weekend");
  press(Key::Right);
  picture("weekend_sprint");
  press(Key::Confirm);
  CHECK_TEXT(screen(), "Home");
  press(Key::Confirm);
  CHECK_TEXT(screen(), "Calendar");
  picture("calendar");
  press(Key::Right);
  press(Key::Confirm);
  CHECK_TEXT(screen(), "Weekend");
  press(Key::Back);
  CHECK_TEXT(screen(), "Calendar");
  press(Key::Back);
  press(Key::Left);
  picture("drivers");
  press(Key::Confirm);
  picture("teams");
  press(Key::Back);
  CHECK_TEXT(screen(), "Home");
}

TEST(HomeInOtherMoments) {
  begin();
  settings.clock12 = 1;
  settings.showBattery = 0;
  settings.setTimeZone("Europe/Berlin");
  fake::now = 1804654800 + 3600 * 24 * 57;  // 2027-05-04, after the second race
  picture("home_berlin");
  fake::now = 1830000000;  // 2027-12-28
  picture("home_season_over");
  fake::now = 0;
  picture("home_no_clock");
}

TEST(HomeBeforeASprintWithALowBattery) {
  begin();
  settings.clock12 = 1;
  settings.setTimeZone("America/New_York");
  fake::battery = 8;
  fake::now = 1808681400;  // 2027-04-25, a week before the second race
  picture("home_sprint_low_battery");
  fake::battery = 100;
  fake::now = 0;
  picture("home_no_clock_full_battery");
}

TEST(TheCountdownAsksToBeDrawn) {
  begin();
  fake::draw();
  CHECK(!fake::pass(1000));
  fake::now += 60;
  CHECK(fake::pass(1000));
}

TEST(SleepScreens) {
  begin();
  SleepScreen::draw(fake::gfx());
  CHECK(fake::save(pictureFolder + "/sleep_dark.pbm"));
  settings.sleepScreen = 1;
  fake::now = 1804305600;  // 2027-03-06 04:00: a day to go
  SleepScreen::draw(fake::gfx());
  CHECK(fake::save(pictureFolder + "/sleep_light.pbm"));
  CHECK_EQ(SleepScreen::validForS(), 20u * 3600 + 300);
  settings.setTimeZone("Europe/Berlin");
  CHECK_EQ(SleepScreen::validForS(), 19u * 3600 + 300);
  settings.sleepScreen = 2;
  CHECK_EQ(SleepScreen::validForS(), 0u);
}

TEST(ReplaysARace) {
  begin();
  press(Key::Right);
  CHECK_TEXT(screen(), "RaceList");
  picture("races_loading");
  CHECK(activities.top().preventAutoSleep());
  fake::drain();
  picture("races_season");
  press(Key::Down);
  picture("races");
  press(Key::Confirm);
  CHECK_TEXT(screen(), "Replay");
  picture("replay_loading");
  fake::drain();
  CHECK(activities.top().moving());
  for (int i = 0; i < 20; i++) fake::pass(1000);
  picture("replay_racing");
  for (int i = 0; i < 42; i++) fake::pass(1000);
  press(Key::Down);
  picture("replay_safety_car");
  for (int i = 0; i < 40; i++) fake::pass(1000);
  press(Key::Confirm);
  CHECK(!activities.top().moving());
  picture("replay_paused");
  press(Key::Left);
  CHECK_TEXT(screen(), "Tyres");
  picture("tyres");
  press(Key::Confirm);
  CHECK_TEXT(screen(), "LapChart");
  press(Key::Down);
  picture("lap_chart");
  press(Key::Back);
  CHECK_TEXT(screen(), "Replay");
  press(Key::Confirm);
  for (int i = 0; i < 400; i++) fake::pass(1000);
  picture("replay_finished");
  press(Key::Back);
  // The same race again is still there.
  press(Key::Confirm);
  CHECK(activities.top().moving());
}

TEST(ReplaysAnOldRace) {
  begin();
  press(Key::Right);
  fake::drain();
  press(Key::Confirm);
  picture("season_list");
  press(Key::Right);
  pressTimes(Key::Down, 5);
  picture("season_list_2011");
  press(Key::Confirm);
  fake::drain();
  picture("races_2011");
  press(Key::Confirm);
  fake::drain();
  for (int i = 0; i < 30; i++) fake::pass(1000);
  picture("replay_2011");
  press(Key::Confirm);
  press(Key::Left);
  picture("pit_stops");
}

TEST(SwitchesBetweenSeasons) {
  begin();
  press(Key::Right);
  fake::drain();
  CHECK_EQ(raceLoader.year(), 2026);
  press(Key::Confirm);  // open the list and leave it again: nothing changes
  press(Key::Up);
  press(Key::Back);
  CHECK_TEXT(screen(), "RaceList");
  CHECK_EQ(raceLoader.year(), 2026);
  press(Key::Confirm);
  press(Key::Right);
  pressTimes(Key::Down, 5);
  press(Key::Confirm);
  fake::drain();
  CHECK_EQ(raceLoader.year(), 2011);
  press(Key::Up);  // from the top row back to the season
  press(Key::Confirm);
  press(Key::Left);
  pressTimes(Key::Up, 5);
  press(Key::Confirm);
  fake::drain();
  CHECK_EQ(raceLoader.year(), 2026);
  press(Key::Back);
  CHECK_TEXT(screen(), "Home");
  press(Key::Confirm);
  press(Key::Back);
  press(Key::Right);  // the season looked at last is still there
  CHECK(raceLoader.listState() == RaceLoader::State::Ready);
}

TEST(ShowsAFullSeason) {
  begin();
  std::string t = "circuit_key,circuit_short_name,date_end,date_start,is_cancelled,location,session_key\n";
  for (int i = 0; i < 24; i++) {
    char row[128];
    const int month = 3 + i / 3, day = 2 + i % 3 * 9;
    snprintf(row, sizeof row, "%d,Town,2025-%02d-%02d 17:00:00+00:00,2025-%02d-%02d 15:00:00+00:00,False,Town,%d\n",
             TRACKS[i].circuitKey, month, day, month, day, 9500 + i);
    t += row;
  }
  fake::openF1.canned["sessions?year=2025&session_name=Race"] = t;
  press(Key::Right);
  press(Key::Confirm);
  press(Key::Down);
  press(Key::Confirm);
  fake::drain();
  pressTimes(Key::Down, 2);
  press(Key::Right);
  picture("races_full_season");
}

TEST(SaysWhyARaceDidntLoad) {
  begin(false);
  press(Key::Right);
  fake::drain();
  picture("races_no_wifi");
  wifiStore.save("Pit Lane", "chequered flag");
  press(Key::Confirm);  // Retry
  fake::drain();
  press(Key::Confirm);
  fake::openF1.failAt[static_cast<int>(fake::openF1.asked.size()) + 2] = Problem::Busy;
  fake::drain();
  picture("replay_busy");
  press(Key::Confirm);  // Retry
  fake::drain();
  CHECK(activities.top().moving());
}

TEST(ChangesSettings) {
  begin();
  press(Key::Up);
  CHECK_TEXT(screen(), "Settings");
  picture("settings_general");
  press(Key::Down);
  press(Key::Confirm);
  CHECK_EQ(int{settings.clock12}, 1);
  press(Key::Right);
  picture("settings_display");
  press(Key::Down);
  press(Key::Confirm);
  CHECK_EQ(settings.sleepMinutes(), 15);
  press(Key::Right);
  picture("settings_replay");
  press(Key::Confirm);
  CHECK_EQ(settings.replayRate(), 20);
  press(Key::Right);
  picture("settings_network");
  press(Key::Right);  // around to the first
  press(Key::Back);
  // After a restart they are still there.
  settings = {};
  fake::start();
  CHECK_EQ(int{settings.clock12}, 1);
  CHECK_EQ(settings.sleepMinutes(), 15);
  CHECK_EQ(settings.replayRate(), 20);
}

TEST(SettingsTableIsSound) {
  for (int i = 0; i < SETTINGS_COUNT; i++) {
    const SettingInfo& s = SETTINGS[i];
    if (s.kind != SettingInfo::Kind::Choice) continue;
    CHECK(strlen(s.key) <= 15);  // the most the storage takes
    CHECK(settings.*s.field < s.count);
    for (int k = 0; k < i; k++) CHECK(!SETTINGS[k].key || strcmp(SETTINGS[k].key, s.key) != 0);
  }
}

TEST(PicksATimeZone) {
  begin();
  press(Key::Up);
  press(Key::Confirm);
  CHECK_TEXT(screen(), "TimeZone");
  picture("time_zone_regions");
  pressTimes(Key::Up, 3);  // from UTC past Pacific and Indian to Europe
  press(Key::Confirm);
  CHECK_TEXT(screen(), "TimeZoneCity");
  picture("time_zone_cities");
  press(Key::Confirm);
  CHECK_TEXT(screen(), "Settings");
  CHECK(std::string(settings.timeZone).rfind("Europe/", 0) == 0);
}

TEST(AddsANetworkOnTheDevice) {
  begin();
  press(Key::Up);
  press(Key::Left);
  press(Key::Confirm);
  CHECK_TEXT(screen(), "Networks");
  picture("networks");
  press(Key::Confirm);
  CHECK_TEXT(screen(), "Scan");
  fake::drain();
  netTask.scan();
  fake::drain();
  picture("scan");
  press(Key::Down);
  press(Key::Confirm);
  CHECK_TEXT(screen(), "Keyboard");
  pressTimes(Key::Confirm, 3);  // "qqq"
  picture("keyboard");
  pressTimes(Key::Up, 2);  // to the row of wide keys
  pressTimes(Key::Left, 1);
  press(Key::Confirm);  // Done: too short
  CHECK_TEXT(screen(), "Keyboard");
  picture("keyboard_too_short");
  press(Key::Down);
  press(Key::Down);
  pressTimes(Key::Confirm, 5);
  pressTimes(Key::Up, 2);
  press(Key::Confirm);
  CHECK_TEXT(screen(), "Join");
  picture("join");
  fake::drain();
  picture("joined");
  WifiStore::Network n;
  CHECK(wifiStore.get(0, n));
  CHECK_TEXT(n.name, "Grandstand");
  CHECK_EQ(strlen(n.password), 8u);
  press(Key::Confirm);
  CHECK_TEXT(screen(), "Settings");
}

TEST(ForgetsANetwork) {
  begin();
  press(Key::Up);
  press(Key::Left);
  press(Key::Confirm);
  press(Key::Left);
  picture("forget");
  press(Key::Back);
  CHECK_EQ(wifiStore.count(), 1);
  press(Key::Left);
  press(Key::Confirm);
  CHECK_EQ(wifiStore.count(), 0);
}

TEST(RemembersEightNetworks) {
  begin(false);
  char name[16];
  for (int i = 0; i < 10; i++) {
    snprintf(name, sizeof name, "Network %d", i);
    wifiStore.save(name, "password");
  }
  CHECK_EQ(wifiStore.count(), 8);
  WifiStore::Network n;
  CHECK(!wifiStore.find("Network 0", n));
  wifiStore.used("Network 5");
  WifiStore again;
  again.load();
  CHECK_EQ(again.count(), 8);
  again.get(0, n);
  CHECK_TEXT(n.name, "Network 5");
  CHECK_TEXT(n.password, "password");
  char raw[2048];
  const size_t size = Store::getBlob("networks", raw, sizeof raw);
  CHECK(std::string(raw, size).find("password") == std::string::npos);
}

TEST(SetsUpWithAPhone) {
  begin(false);
  press(Key::Up);
  press(Key::Left);
  picture("settings_no_wifi");
  press(Key::Down);
  press(Key::Confirm);
  CHECK_TEXT(screen(), "PhoneSetup");
  picture("phone_setup");
  press(Key::Back);
  CHECK_TEXT(screen(), "Settings");
}

TEST(AboutAndCrash) {
  begin();
  openActivity<AboutActivity>();
  activities.apply();
  picture("about");
  openActivity<CrashActivity>();
  activities.apply();
  picture("crash");
  press(Key::Confirm);
  CHECK_TEXT(screen(), "About");
}
