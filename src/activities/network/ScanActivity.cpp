#include "ScanActivity.h"

#include <string>

#include "JoinActivity.h"
#include "WifiStore.h"
#include "activities/util/KeyboardActivity.h"

void ScanActivity::onEnter() {
  searching = true;
  netTask.scan();
}

bool ScanActivity::tick(uint32_t) {
  if (!searching || netTask.status().state != NetTask::State::Idle) return false;
  searching = false;
  count = netTask.found(nets);
  list.begin(count + 1);  // and "Other network"
  list.picked = 0;
  return true;
}

void ScanActivity::choose(int i) {
  if (i == count) {
    openActivity<KeyboardActivity>("Network name", "", 32, 1, [](const char* text) {
      replaceActivity<JoinActivity>(text, JoinActivity::Password::Ask);
    });
    return;
  }
  WifiStore::Network saved;
  const bool known = wifiStore.find(nets[i].name, saved);
  openActivity<JoinActivity>(nets[i].name, nets[i].open ? JoinActivity::Password::None
                                           : known      ? JoinActivity::Password::Saved
                                                        : JoinActivity::Password::Ask);
}

void ScanActivity::onKey(Key k) {
  if (k == Key::Back) {
    activities.back();
  } else if (searching) {
    return;
  } else if (k == Key::Confirm) {
    choose(list.picked);
  } else if (k == Key::Left) {
    onEnter();
  } else if (k == Key::Up || k == Key::Down) {
    list.step(k == Key::Up ? -1 : 1);
  }
}

void ScanActivity::draw(Gfx& g) {
  const int top = ui::header(g, "Wi-Fi networks", "", "Add a network") + 20;
  if (searching) {
    ui::paragraph(g, fonts::c700_34, ui::MARGIN, top + 40, ui::innerWidth(g), 42, "Looking for networks\u2026");
    ui::keyBar(g, "Back", "", "", "");
    return;
  }
  static const char* const SIGNAL[] = {"", "weak", "fair", "good", "strong"};
  list.draw(
      g, top, ui::bottom(g), [&](int i) { return i < count ? nets[i].name : "Other network\u2026"; },
      [&](int i) { return i < count ? SIGNAL[nets[i].bars] : nullptr; });
  ui::keyBar(g, "Back", "Join", "Search", "");
}
