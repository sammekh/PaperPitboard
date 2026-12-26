#pragma once

#include <Mutex.h>
#include <stdint.h>

// The saved Wi-Fi networks, up to 8, the last one used first. Used by the main
// task and the network task.
//
// Passwords are stored mixed with the chip's own number, so they don't show in a
// copy of the flash. That hides them from a glance, not from an attacker with the device.
class WifiStore {
 public:
  static constexpr int MAX = 8;
  struct Network {
    char name[33];
    char password[65];  // empty: an open network
  };

  void load();
  int count() const;
  bool get(int i, Network& out) const;  // 0 = the last one used
  bool find(const char* name, Network& out) const;
  void save(const char* name, const char* password);  // new or changed; also makes it the first
  void used(const char* name);                        // it worked: makes it the first
  void forget(const char* name);

  // The password of the device's own network for the phone setup, made once.
  const char* setupPassword() const { return ownPassword; }

 private:
  void store();
  void toFront(int i);
  int indexOf(const char* name) const;

  Network net[MAX] = {};
  int n = 0;
  char ownPassword[9] = "";
  mutable Mutex lock;
};

extern WifiStore wifiStore;
