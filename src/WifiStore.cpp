#include "WifiStore.h"

#include <HalSystem.h>
#include <Log.h>
#include <Text.h>

#include <memory>

#include "Store.h"

WifiStore wifiStore;

namespace {
void mix(uint8_t* p, size_t n) {  // the same step hides and shows
  uint8_t id[6] = {};
  HalSystem::chipId(id);
  uint32_t x = 2166136261u;
  for (const uint8_t b : id) x = (x ^ b) * 16777619u;
  for (size_t i = 0; i < n; i++) {
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    p[i] ^= static_cast<uint8_t>(x);
  }
}
}  // namespace

void WifiStore::load() {
  n = static_cast<int>(Store::getBlob("networks", net, sizeof net) / sizeof net[0]);
  mix(reinterpret_cast<uint8_t*>(net), n * sizeof net[0]);
  for (int i = 0; i < n; i++) net[i].name[sizeof net[i].name - 1] = net[i].password[sizeof net[i].password - 1] = '\0';
  if (!Store::getText("setupPassword", ownPassword, sizeof ownPassword) || strlen(ownPassword) < 8) {
    // Without letters that look alike: it is in the QR code, but people may also type it.
    static constexpr char LETTERS[] = "abcdefghjkmnpqrstuvwxyz23456789";
    for (int i = 0; i < 8; i++) ownPassword[i] = LETTERS[HalSystem::random() % (sizeof LETTERS - 1)];
    ownPassword[8] = '\0';
    Store::setText("setupPassword", ownPassword);
  }
  LOG_INF("WIF", "%d saved networks", n);
}

void WifiStore::store() {
  std::unique_ptr<uint8_t[]> copy(new uint8_t[sizeof net]);
  memcpy(copy.get(), net, sizeof net);
  mix(copy.get(), n * sizeof net[0]);
  Store::setBlob("networks", copy.get(), n * sizeof net[0]);
}

int WifiStore::indexOf(const char* name) const {
  for (int i = 0; i < n; i++)
    if (strcmp(net[i].name, name) == 0) return i;
  return -1;
}

void WifiStore::toFront(int i) {
  const Network first = net[i];
  for (; i > 0; i--) net[i] = net[i - 1];
  net[0] = first;
}

int WifiStore::count() const { return n; }

bool WifiStore::get(int i, Network& out) const {
  const Lock l(lock);
  if (i < 0 || i >= n) return false;
  out = net[i];
  return true;
}

bool WifiStore::find(const char* name, Network& out) const {
  const Lock l(lock);
  const int i = indexOf(name);
  if (i < 0) return false;
  out = net[i];
  return true;
}

void WifiStore::save(const char* name, const char* password) {
  const Lock l(lock);
  int i = indexOf(name);
  if (i < 0) {
    if (n < MAX) n++;
    i = n - 1;  // full: the one used longest ago makes room
    copyText(net[i].name, name);
  }
  copyText(net[i].password, password);
  toFront(i);
  store();
}

void WifiStore::used(const char* name) {
  const Lock l(lock);
  const int i = indexOf(name);
  if (i <= 0) return;
  toFront(i);
  store();
}

void WifiStore::forget(const char* name) {
  const Lock l(lock);
  const int i = indexOf(name);
  if (i < 0) return;
  for (int k = i; k < n - 1; k++) net[k] = net[k + 1];
  net[--n] = {};
  store();
}
