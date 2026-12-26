#pragma once

#include <Mutex.h>
#include <Problem.h>
#include <stdint.h>

// Everything that needs Wi-Fi, in one task of its own: syncs, race downloads,
// looking for networks, and the phone setup. Wi-Fi is only on while it is needed.
class NetTask {
 public:
  enum class State : uint8_t {
    Idle,
    Syncing,
    Scanning,
    Joining,      // trying a network entered on the device
    SetupStarts,  // the phone setup, from here on
    SetupWaits,
    SetupPhone,   // a phone has joined
    SetupTrying,  // what the page sent
    SetupFailed,  // problem says why; the page can try again
    SetupDone,
  };
  struct Status {
    State state = State::Idle;
    Problem problem = Problem::None;  // of what ended last
    char name[33] = "";               // the network it is about
    char setupName[24] = "", setupPassword[9] = "";
    uint32_t changes = 0;  // counts up: draw again
  };
  struct Found {
    char name[33];
    bool open;
    uint8_t bars;  // 1..4
  };
  static constexpr int MAX_FOUND = 20;

  void begin();
  Status status() const;
  bool busy() const { return working || status().state != State::Idle; }

  bool online() const { return radio; }  // Wi-Fi is on, perhaps only just in case

  void kick();  // the race loader has work
  void sync();
  void scan();
  int found(Found (&out)[MAX_FOUND]) const;           // of the last scan, strongest first
  void join(const char* name, const char* password);  // saves it if it works
  void startSetup();
  void stopSetup();
  bool setupWanted() const { return wantSetup; }

  // The phone's time zone, once after the page sent it.
  bool takeTimeZone(char (&out)[40]);

  // The setup page (SetupPortal).
  void pageSent(const char* name, const char* password, const char* timeZone);
  void pageWantsScan() { pageScan = true; }

 private:
  static void run(void* self);
  void loop();
  void set(State s, Problem p = Problem::None, const char* name = nullptr);
  void radioOn(bool withOwnNetwork);
  void radioOff();
  Problem connect(const char* name, const char* password);
  Problem connectSaved();  // the last one used, else the strongest saved one in range
  Problem syncClock();
  void doSync();
  void doRaces();
  void doScan();
  void doJoin();
  void openSetup();
  void closeSetup();
  void setupStep();

  mutable Mutex lock;
  void* task = nullptr;
  Status now;
  volatile bool wantSync = false, wantScan = false, wantJoin = false, wantSetup = false, wantStop = false;
  volatile bool working = false;
  volatile bool pageWaiting = false, pageScan = false;
  char askName[33] = "", askPassword[65] = "";
  char timeZone[40] = "";
  Found nets[MAX_FOUND] = {};
  int netCount = 0;
  volatile bool radio = false;
  int64_t lingerUntil = 0;  // Wi-Fi stays on a while after a race: the next one starts sooner
  int64_t setupSince = 0, doneAt = 0;
};

extern NetTask netTask;
