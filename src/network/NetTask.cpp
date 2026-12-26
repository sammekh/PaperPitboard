#include "NetTask.h"

#include <HalClock.h>
#include <HalSystem.h>
#include <Log.h>
#include <SeasonFetcher.h>
#include <Text.h>
#include <esp_event.h>
#include <esp_netif.h>
#include <esp_netif_sntp.h>
#include <esp_timer.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>
#include <freertos/task.h>
#include <stdio.h>
#include <string.h>

#include <memory>
#include <new>

#include "HttpSource.h"
#include "RaceLoader.h"
#include "SeasonStore.h"
#include "SetupPortal.h"
#include "Store.h"
#include "WifiStore.h"

NetTask netTask;

static constexpr int64_t SECOND = 1000000;
static constexpr int LINGER_S = 90;
static constexpr int SETUP_IDLE_S = 600;  // the setup closes itself without a phone
static constexpr EventBits_t GOT_IP = 1, DISCONNECTED = 2;

static EventGroupHandle_t events;
static volatile int reason;   // why the last connection failed
static volatile bool joined;  // with an address
static SetupPortal portal;

static void onWifi(void*, esp_event_base_t base, int32_t id, void* data) {
  if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    reason = static_cast<const wifi_event_sta_disconnected_t*>(data)->reason;
    joined = false;
    xEventGroupSetBits(events, DISCONNECTED);
  } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    joined = true;
    xEventGroupSetBits(events, GOT_IP);
  }
}

void NetTask::begin() {
  events = xEventGroupCreate();
  esp_netif_init();
  esp_event_loop_create_default();
  esp_netif_create_default_wifi_sta();
  portal.begin(esp_netif_create_default_wifi_ap());
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  cfg.nvs_enable = 0;  // the driver keeps nothing in the settings partition
  // Less for the radio, more for the encrypted connection: the answers are small.
  cfg.static_rx_buf_num = 6;
  cfg.dynamic_rx_buf_num = 12;
  cfg.dynamic_tx_buf_num = 12;
  cfg.rx_ba_win = 6;
  if (esp_wifi_init(&cfg) != ESP_OK) LOG_ERR("NET", "Wi-Fi didn't start");
  esp_wifi_set_storage(WIFI_STORAGE_RAM);
  esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, onWifi, nullptr);
  esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, onWifi, nullptr);
  esp_sntp_config_t sntp = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
  sntp.start = false;
  esp_netif_sntp_init(&sntp);

  uint8_t id[6];
  HalSystem::chipId(id);
  snprintf(now.setupName, sizeof now.setupName, "PaperPitboard-%02X%02X", id[4], id[5]);
  copyText(now.setupPassword, wifiStore.setupPassword());
  TaskHandle_t h = nullptr;
  xTaskCreate(run, "net", 8192, this, 5, &h);
  task = h;
}

// ---------------------------------------------------------------- asked by the main task

NetTask::Status NetTask::status() const {
  const Lock l(lock);
  return now;
}

void NetTask::set(State s, Problem p, const char* name) {
  const Lock l(lock);
  now.state = s;
  now.problem = p;
  if (name) copyText(now.name, name);
  now.changes++;
  LOG_INF("NET", "state %d, problem %d", static_cast<int>(s), static_cast<int>(p));
}

void NetTask::kick() {
  if (task) xTaskNotifyGive(static_cast<TaskHandle_t>(task));
}

void NetTask::sync() {
  wantSync = true;
  kick();
}

void NetTask::scan() {
  set(State::Scanning);
  wantScan = true;
  kick();
}

void NetTask::join(const char* name, const char* password) {
  {
    const Lock l(lock);
    copyText(askName, name);
    copyText(askPassword, password);
  }
  set(State::Joining, Problem::None, name);
  wantJoin = true;
  kick();
}

void NetTask::startSetup() {
  wantStop = false;
  set(State::SetupStarts);
  wantSetup = true;
  kick();
}

void NetTask::stopSetup() {
  wantSetup = false;
  wantStop = true;
  kick();
}

int NetTask::found(Found (&out)[MAX_FOUND]) const {
  const Lock l(lock);
  memcpy(out, nets, sizeof nets);
  return netCount;
}

bool NetTask::takeTimeZone(char (&out)[40]) {
  if (!timeZone[0]) return false;
  const Lock l(lock);
  copyText(out, timeZone);
  timeZone[0] = '\0';
  return true;
}

void NetTask::pageSent(const char* name, const char* password, const char* zone) {
  const Lock l(lock);
  copyText(askName, name);
  copyText(askPassword, password);
  copyText(timeZone, zone);
  pageWaiting = true;
}

// ---------------------------------------------------------------- the radio

void NetTask::radioOn(bool withOwnNetwork) {
  radioOff();
  esp_wifi_set_mode(withOwnNetwork ? WIFI_MODE_APSTA : WIFI_MODE_STA);
  radio = esp_wifi_start() == ESP_OK;
}

void NetTask::radioOff() {
  if (radio) esp_wifi_stop();
  radio = false;
  joined = false;
  lingerUntil = 0;
}

Problem NetTask::connect(const char* name, const char* password) {
  wifi_config_t w = {};
  memcpy(w.sta.ssid, name, strnlen(name, sizeof w.sta.ssid));
  memcpy(w.sta.password, password, strnlen(password, sizeof w.sta.password));
  w.sta.threshold.authmode = password[0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN;
  esp_wifi_set_config(WIFI_IF_STA, &w);
  reason = 0;
  for (int attempt = 0; attempt < 2; attempt++) {
    xEventGroupClearBits(events, GOT_IP | DISCONNECTED);
    esp_wifi_connect();
    if (xEventGroupWaitBits(events, GOT_IP | DISCONNECTED, pdTRUE, pdFALSE, pdMS_TO_TICKS(20000)) & GOT_IP) {
      LOG_INF("NET", "joined, heap %u", static_cast<unsigned>(HalSystem::freeHeap()));
      return Problem::None;
    }
  }
  esp_wifi_disconnect();
  LOG_ERR("NET", "not joined: reason %d", reason);
  switch (reason) {
    case WIFI_REASON_NO_AP_FOUND:
      return Problem::NetworkNotFound;
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_MIC_FAILURE:
      return Problem::WrongPassword;
    default:
      return Problem::JoinFailed;
  }
}

Problem NetTask::connectSaved() {
  WifiStore::Network n;
  if (!wifiStore.get(0, n)) return Problem::NoNetworkSaved;
  if (joined) return Problem::None;
  radioOn(false);
  char first[33];
  copyText(first, n.name);
  Problem p = connect(n.name, n.password);
  if (p != Problem::None && wifiStore.count() > 1) {  // somewhere else today?
    doScan();
    for (int i = 0; i < netCount && p != Problem::None; i++) {
      if (strcmp(nets[i].name, first) == 0 || !wifiStore.find(nets[i].name, n)) continue;
      p = connect(n.name, n.password);
      if (p == Problem::None) wifiStore.used(n.name);
    }
  }
  if (p != Problem::None) radioOff();
  return p;
}

// Called with the radio on.
void NetTask::doScan() {
  wifi_scan_config_t cfg = {};
  if (esp_wifi_scan_start(&cfg, true) != ESP_OK) return;
  uint16_t n = 24;
  std::unique_ptr<wifi_ap_record_t[]> r(new (std::nothrow) wifi_ap_record_t[n]);
  if (!r) {
    esp_wifi_clear_ap_list();
    return;
  }
  esp_wifi_scan_get_ap_records(&n, r.get());  // strongest first
  const Lock l(lock);
  netCount = 0;
  for (int i = 0; i < n && netCount < MAX_FOUND; i++) {
    const char* name = reinterpret_cast<const char*>(r[i].ssid);
    bool skip = !name[0];
    for (int k = 0; k < netCount && !skip; k++) skip = strcmp(nets[k].name, name) == 0;
    if (skip) continue;
    Found& f = nets[netCount++];
    copyText(f.name, name);
    f.open = r[i].authmode == WIFI_AUTH_OPEN;
    f.bars = r[i].rssi > -55 ? 4 : r[i].rssi > -67 ? 3 : r[i].rssi > -78 ? 2 : 1;
  }
  LOG_INF("NET", "%d networks in range", netCount);
}

// ---------------------------------------------------------------- syncs and races

Problem NetTask::syncClock() {
  esp_netif_sntp_start();
  const bool ok = esp_netif_sntp_sync_wait(pdMS_TO_TICKS(10000)) == ESP_OK;
  if (ok) halClock.saveSystemTime();
  return ok ? Problem::None : Problem::NoClock;
}

namespace {

// Races the user picked, and the setup, go before a sync.
class SyncProgress : public Progress {
 public:
  void say(const char*) override {}
  bool stopped() const override { return raceLoader.wanted() || netTask.setupWanted(); }
};

struct SyncWork {
  Season have, season;
  Standings drivers, teams;
};

Problem fetchAll(SyncWork& w) {
  SyncProgress progress;
  HttpSource openF1(OPENF1, progress), jolpica(JOLPICA, progress);
  SeasonFetcher fetcher(openF1, jolpica);
  const time_t t = HalClock::now();
  seasonStore.copy(w.have);
  const Problem season = fetcher.fetchSeason(w.have, t, w.season);
  if (season == Problem::Cancelled) return season;
  const Season& s = season == Problem::None ? w.season : w.have;
  const Problem drivers = fetcher.fetchStandings(s, t, false, w.drivers);
  const Problem teams = drivers == Problem::None ? fetcher.fetchStandings(s, t, true, w.teams) : drivers;
  seasonStore.update(season == Problem::None ? &w.season : nullptr, drivers == Problem::None ? &w.drivers : nullptr,
                     teams == Problem::None ? &w.teams : nullptr);
  return season != Problem::None ? season : teams;
}

}  // namespace

void NetTask::doSync() {
  if (!wifiStore.count()) return;
  set(State::Syncing);
  Problem p = connectSaved();
  if (p == Problem::None) {
    const Problem clock = syncClock();
    const std::unique_ptr<SyncWork> w(new (std::nothrow) SyncWork);
    p = w ? fetchAll(*w) : Problem::OutOfMemory;
    if (p == Problem::None) p = clock;
    if (p == Problem::None) Store::setInt("lastSync", HalClock::now());
  }
  if (p == Problem::Cancelled) {
    if (raceLoader.wanted()) wantSync = true;  // again afterwards
    p = Problem::None;
  } else {
    radioOff();
  }
  // Not over a setup that was asked for meanwhile.
  if (status().state == State::Syncing) set(State::Idle, p);
}

void NetTask::doRaces() {
  const Problem p = connectSaved();
  if (p != Problem::None) {
    raceLoader.fail(p);
    return;
  }
  // The device has never had the time: which races are over depends on it.
  if (!HalClock::now()) syncClock();
  HttpSource openF1(OPENF1, raceLoader.progress()), jolpica(JOLPICA, raceLoader.progress());
  raceLoader.work(openF1, jolpica);
  lingerUntil = esp_timer_get_time() + LINGER_S * SECOND;
}

void NetTask::doJoin() {
  char name[33], password[65];
  {
    const Lock l(lock);
    copyText(name, askName);
    copyText(password, askPassword);
    memset(askPassword, 0, sizeof askPassword);
  }
  radioOn(false);
  const Problem p = connect(name, password);
  if (p == Problem::None) {
    wifiStore.save(name, password);
    lingerUntil = esp_timer_get_time() + LINGER_S * SECOND;
    wantSync = true;
  } else {
    radioOff();
  }
  memset(password, 0, sizeof password);
  set(State::Idle, p, name);
}

// ---------------------------------------------------------------- the phone setup

void NetTask::openSetup() {
  radioOn(true);
  wifi_config_t w = {};
  memcpy(w.ap.ssid, now.setupName, strlen(now.setupName));
  memcpy(w.ap.password, now.setupPassword, strlen(now.setupPassword));
  w.ap.ssid_len = strlen(now.setupName);
  w.ap.authmode = WIFI_AUTH_WPA2_PSK;
  w.ap.max_connection = 2;
  w.ap.channel = 1;
  esp_wifi_set_config(WIFI_IF_AP, &w);
  pageWaiting = false;
  pageScan = false;
  portal.start();
  doScan();
  setupSince = esp_timer_get_time();
  if (!wantStop) set(State::SetupWaits);
}

void NetTask::closeSetup() {
  portal.stop();
  radioOff();
}

void NetTask::setupStep() {
  const int64_t t = esp_timer_get_time();
  const State s = status().state;
  if (pageWaiting && s != State::SetupDone) {
    char name[33], password[65];
    {
      const Lock l(lock);
      pageWaiting = false;
      copyText(name, askName);
      copyText(password, askPassword);
      memset(askPassword, 0, sizeof askPassword);
    }
    set(State::SetupTrying, Problem::None, name);
    const Problem p = connect(name, password);
    if (p == Problem::None) wifiStore.save(name, password);
    memset(password, 0, sizeof password);
    esp_wifi_disconnect();
    setupSince = doneAt = esp_timer_get_time();
    set(p == Problem::None ? State::SetupDone : State::SetupFailed, p);
    return;
  }
  if (pageScan) {
    pageScan = false;
    doScan();
  }
  wifi_sta_list_t phones = {};
  esp_wifi_ap_get_sta_list(&phones);
  if (phones.num) setupSince = t;
  if (s == State::SetupWaits && phones.num) set(State::SetupPhone);
  if (s == State::SetupPhone && !phones.num) set(State::SetupWaits);
  if (s == State::SetupDone && t - doneAt > 5 * SECOND) {  // the phone has shown "All set"
    closeSetup();
    set(State::Idle);
    wantSync = true;
  } else if (t - setupSince > SETUP_IDLE_S * SECOND) {
    closeSetup();
    set(State::Idle);
  }
}

// ---------------------------------------------------------------- the task

void NetTask::run(void* self) {
  for (;;) static_cast<NetTask*>(self)->loop();
}

void NetTask::loop() {
  const bool more = wantStop || wantSetup || wantScan || wantJoin || wantSync || raceLoader.wanted();
  ulTaskNotifyTake(pdTRUE, more ? 0 : pdMS_TO_TICKS(250));
  const bool inSetup = portal.running();
  working = true;
  if (wantStop) {
    wantStop = false;
    if (inSetup) closeSetup();
    if (status().state >= State::SetupStarts && !wantSetup) set(State::Idle);
  } else if (wantSetup) {
    wantSetup = false;
    if (!inSetup) openSetup();
  } else if (inSetup) {
    setupStep();
    if (wantSync || raceLoader.wanted()) vTaskDelay(pdMS_TO_TICKS(250));  // they wait for the setup's end
  } else if (wantScan) {
    wantScan = false;
    // Off again at once if it was: without a connection Wi-Fi only costs battery, and it
    // disturbs the USB port.
    const bool wasOn = radio;
    if (!wasOn) radioOn(false);
    doScan();
    if (!wasOn) radioOff();
    set(State::Idle);
  } else if (wantJoin) {
    wantJoin = false;
    doJoin();
  } else if (raceLoader.wanted()) {
    doRaces();
  } else if (wantSync) {
    wantSync = false;
    doSync();
  } else if (radio && lingerUntil && (!joined || esp_timer_get_time() > lingerUntil)) {
    radioOff();
  }
  working = false;
}
