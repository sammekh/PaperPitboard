#include "FakeDevice.h"

#include <HalClock.h>
#include <HalPower.h>
#include <HalSystem.h>
#include <Mutex.h>
#include <SeasonFetcher.h>
#include <Text.h>
#include <string.h>

#include <algorithm>
#include <map>
#include <memory>
#include <vector>

#include "SeasonStore.h"
#include "Settings.h"
#include "Store.h"
#include "WifiStore.h"
#include "activities/home/HomeActivity.h"
#include "network/NetTask.h"
#include "network/RaceLoader.h"

time_t fake::now;
int fake::battery;
bool fake::wifiWorks;
FileSource fake::openF1(""), fake::jolpica("");

static uint32_t uptime;

// ---------------------------------------------------------------- hal

Mutex::Mutex() : handle(nullptr) {}
void Mutex::lock() {}
void Mutex::unlock() {}

HalClock halClock;
void HalClock::begin() {}
time_t HalClock::now() { return fake::now; }
void HalClock::saveSystemTime() {}

HalPower power;
int HalPower::battery() { return fake::battery; }

static HalSystem::Crash lastCrash = {true, "assert failed: example.cpp:42", "Replay", 0x42012345, 0x42054321, 1};
const HalSystem::Crash& HalSystem::crash() { return lastCrash; }
void HalSystem::noteScreen(const char*) {}
uint32_t HalSystem::freeHeap() { return 100000; }
uint32_t HalSystem::lowestHeap() { return 50000; }
uint32_t HalSystem::random() {
  static uint32_t x = 1;
  return x = x * 1103515245u + 12345u;
}
void HalSystem::chipId(uint8_t (&id)[6]) {
  for (int i = 0; i < 6; i++) id[i] = static_cast<uint8_t>(i * 37 + 1);
}
const char* HalSystem::version() { return "1.0.0"; }

// ---------------------------------------------------------------- Store

static std::map<std::string, std::string> stored;

void Store::begin() {}
bool Store::works() { return true; }
size_t Store::getBlob(const char* key, void* out, size_t size) {
  const auto f = stored.find(key);
  if (f == stored.end() || f->second.size() > size) return 0;
  memcpy(out, f->second.data(), f->second.size());
  return f->second.size();
}
void Store::setBlob(const char* key, const void* data, size_t size) {
  stored[key] = std::string(static_cast<const char*>(data), size);
}
bool Store::getByte(const char* key, uint8_t& v) { return getBlob(key, &v, 1) == 1; }
void Store::setByte(const char* key, uint8_t v) { setBlob(key, &v, 1); }
int64_t Store::getInt(const char* key) {
  int64_t v = 0;
  getBlob(key, &v, sizeof v);
  return v;
}
void Store::setInt(const char* key, int64_t v) { setBlob(key, &v, sizeof v); }
bool Store::getText(const char* key, char* out, size_t size) { return getBlob(key, out, size) > 0; }
void Store::setText(const char* key, const char* v) { setBlob(key, v, strlen(v) + 1); }

// ---------------------------------------------------------------- the network task, without Wi-Fi

NetTask netTask;

NetTask::Status NetTask::status() const { return now; }
void NetTask::set(State s, Problem p, const char* name) {
  now.state = s;
  now.problem = p;
  if (name) copyText(now.name, name);
  now.changes++;
}
void NetTask::begin() {
  now = {};
  copyText(now.setupName, "PaperPitboard-1A2B");
  copyText(now.setupPassword, "abcd2345");
}
static bool draining;  // work only gets done in fake::drain(), so that tests see the loading screens
void NetTask::kick() {
  if (draining) loop();
}
void NetTask::sync() { wantSync = true; }
void NetTask::scan() {
  set(State::Scanning);
  wantScan = true;
}
void NetTask::join(const char* name, const char* password) {
  copyText(askName, name);
  copyText(askPassword, password);
  wantJoin = true;
  set(State::Joining, Problem::None, name);
}
void NetTask::startSetup() { set(State::SetupWaits); }
void NetTask::stopSetup() { set(State::Idle); }
int NetTask::found(Found (&out)[MAX_FOUND]) const {
  memcpy(out, nets, sizeof nets);
  return netCount;
}

void NetTask::doScan() {
  static const Found EXAMPLES[] = {{"Pit Lane", false, 4},
                                   {"Grandstand", false, 3},
                                   {"Paddock Guests", true, 2},
                                   {"Team 42 Motorhome Upstairs", false, 1}};
  netCount = 4;
  memcpy(nets, EXAMPLES, sizeof EXAMPLES);
}

void NetTask::loop() {
  if (wantScan) {
    wantScan = false;
    doScan();
    set(State::Idle);
  } else if (wantJoin) {
    wantJoin = false;
    const bool ok = strcmp(askPassword, "wrong password") != 0;
    if (ok) wifiStore.save(askName, askPassword);
    set(State::Idle, ok ? Problem::None : Problem::WrongPassword);
  } else if (raceLoader.wanted()) {
    if (!wifiStore.count()) {
      raceLoader.fail(Problem::NoNetworkSaved);
    } else if (!fake::wifiWorks) {
      raceLoader.fail(Problem::NetworkNotFound);
    } else {
      raceLoader.work(fake::openF1, fake::jolpica);
    }
  } else if (wantSync) {
    wantSync = false;
    SeasonFetcher fetcher(fake::openF1, fake::jolpica);
    Season have, season;
    Standings drivers, teams;
    seasonStore.copy(have);
    const Problem p = fetcher.fetchSeason(have, fake::now, season);
    const bool ok = p == Problem::None;
    const bool d = ok && fetcher.fetchStandings(season, fake::now, false, drivers) == Problem::None;
    const bool t = ok && fetcher.fetchStandings(season, fake::now, true, teams) == Problem::None;
    seasonStore.update(ok ? &season : nullptr, d ? &drivers : nullptr, t ? &teams : nullptr);
    if (ok) Store::setInt("lastSync", fake::now);
    set(State::Idle, p);
  }
}

// ---------------------------------------------------------------- control

static constexpr int PANEL_W = 792, PANEL_H = 528;
static uint8_t frame[PANEL_W / 8 * PANEL_H];

Gfx& fake::gfx() {
  static Gfx g;
  g.begin(frame, PANEL_W, PANEL_H);
  return g;
}

void fake::reset() {
  stored.clear();
  now = 1798286400;  // 2026-12-26 12:00 UTC
  battery = 87;
  wifiWorks = true;
  openF1 = FileSource("");
  jolpica = FileSource("");
  settings = {};
  raceLoader = {};
}

void fake::start() {
  settings.load();
  seasonStore.load();
  wifiStore.load();
  netTask.begin();
  activities = {};
  openActivity<HomeActivity>();
  activities.apply();
}

void fake::press(Key k) {
  activities.top().onKey(k);
  activities.apply();
  pass(0);
}

bool fake::pass(uint32_t ms) {
  uptime += ms;
  bool changed = seasonStore.poll();
  changed |= activities.top().tick(uptime + 1);
  while (activities.apply()) changed = true;
  return changed;
}

void fake::drain() {
  draining = true;
  for (int i = 0; i < 5; i++) {
    netTask.kick();
    pass(0);
  }
  draining = false;
}

void fake::draw() {
  Gfx& g = gfx();
  g.clear(Color::White);
  activities.top().draw(g);
}

bool fake::save(const std::string& path) {
  FILE* f = fopen(path.c_str(), "wb");
  if (!f) return false;
  fprintf(f, "P4\n%d %d\n", PANEL_H, PANEL_W);
  // The panel's rows are the picture's columns, from the right: see Gfx::pixel.
  const auto black = [](int x, int y) {
    return !(frame[(PANEL_H - 1 - x) * (PANEL_W / 8) + y / 8] >> (7 - y % 8) & 1);
  };
  for (int y = 0; y < PANEL_W; y++) {
    uint8_t row[PANEL_H / 8] = {};
    for (int x = 0; x < PANEL_H; x++) {
      if (!black(x, y)) continue;
      row[x / 8] |= 0x80 >> (x % 8);
    }
    fwrite(row, 1, sizeof row, f);
  }
  fclose(f);
  return true;
}
