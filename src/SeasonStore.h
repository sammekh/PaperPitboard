#pragma once

#include <Mutex.h>
#include <Season.h>

#include <memory>

// The season and the standings on show. The network task brings new ones, the
// main task takes them over between two screens (poll), so that a screen never
// sees half of a change.
class SeasonStore {
 public:
  void load();  // what the last sync saved, or the built-in season

  // Main task.
  const Season& season() const { return current.season; }
  const Standings& drivers() const { return current.drivers; }
  const Standings& teams() const { return current.teams; }
  bool poll();  // true: something changed

  // Network task.
  void copy(Season& out);
  // The parts that are not nullptr are shown from the next poll() on, and saved.
  void update(const Season* s, const Standings* drivers, const Standings* teams);

 private:
  struct Data {
    Season season;
    Standings drivers, teams;
  };
  Data current;
  std::unique_ptr<Data> fresh;  // waiting for poll()
  volatile bool changed = false;
  Mutex lock;
};

extern SeasonStore seasonStore;
