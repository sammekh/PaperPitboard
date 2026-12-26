#include "SettingsActivity.h"

#include <HalPower.h>
#include <stdio.h>

#include "AboutActivity.h"
#include "Store.h"
#include "TimeZoneActivity.h"
#include "WifiStore.h"
#include "activities/network/NetworksActivity.h"
#include "activities/network/PhoneSetupActivity.h"
#include "components/Dates.h"
#include "network/NetTask.h"

using Opens = SettingInfo::Opens;

static constexpr int TABS = static_cast<int>(SettingTab::Count);
static const char* const TAB_NAMES[TABS] = {"General", "Display", "Replay", "Network"};

void SettingsActivity::showTab(int d) {
  tab = (tab + d + TABS) % TABS;
  int n = 0;
  for (int i = 0; i < SETTINGS_COUNT && n < 8; i++)
    if (static_cast<int>(SETTINGS[i].tab) == tab) rows[n++] = &SETTINGS[i];
  list.begin(n);
  list.picked = 0;
}

void SettingsActivity::choose(const SettingInfo& s) {
  if (s.kind == SettingInfo::Kind::Choice) {
    changeSetting(s);
    return;
  }
  switch (s.opens) {
    case Opens::TimeZone:
      openActivity<TimeZoneActivity>();
      break;
    case Opens::About:
      openActivity<AboutActivity>();
      break;
    case Opens::Networks:
      openActivity<NetworksActivity>();
      break;
    case Opens::PhoneSetup:
      openActivity<PhoneSetupActivity>();
      break;
    case Opens::SyncNow:
      if (wifiStore.count() && !netTask.busy()) netTask.sync();
      break;
    case Opens::None:
      break;
  }
}

void SettingsActivity::onKey(Key k) {
  switch (k) {
    case Key::Back:
      activities.back();
      break;
    case Key::Confirm:
      choose(*rows[list.picked]);
      break;
    case Key::Left:
      showTab(-1);
      break;
    case Key::Right:
      showTab(1);
      break;
    case Key::Up:
      list.step(-1);
      break;
    case Key::Down:
      list.step(1);
      break;
    default:
      break;
  }
}

bool SettingsActivity::tick(uint32_t) {
  const uint32_t now = netTask.status().changes;
  const bool changed = now != seen && tab == static_cast<int>(SettingTab::Network);
  seen = now;
  return changed;
}

const char* SettingsActivity::value(const SettingInfo& s) {
  if (s.kind == SettingInfo::Kind::Choice) return s.labels[settings.*s.field];
  switch (s.opens) {
    case Opens::TimeZone: {
      snprintf(text, sizeof text, "%s", settings.timeZone);
      for (char* p = text; *p; p++)
        if (*p == '_') *p = ' ';
      return text;
    }
    case Opens::Networks:
      snprintf(text, sizeof text, "%d saved", wifiStore.count());
      return text;
    case Opens::SyncNow:
      return netTask.status().state == NetTask::State::Syncing ? "Syncing\u2026" : nullptr;
    default:
      return nullptr;
  }
}

void SettingsActivity::drawTabs(Gfx& g, int top) const {
  const int w = ui::innerWidth(g) / TABS;
  for (int i = 0; i < TABS; i++) {
    const int x = ui::MARGIN + i * w;
    if (i == tab) g.fill(x, top, w, 46, Color::Black);
    g.textIn(fonts::c700_29, x + w / 2, top, 46, Align::Center, TAB_NAMES[i], i == tab ? Color::White : Color::Black);
  }
  g.fill(ui::MARGIN, top + 46, ui::innerWidth(g), 3, Color::Black);
}

void SettingsActivity::draw(Gfx& g) {
  const int top = ui::header(g, "PaperPitboard", "", "Settings") + 12;
  if (settings.showBattery) ui::battery(g, 18, power.battery());
  drawTabs(g, top);
  const int end = list.draw(
      g, top + 62, ui::bottom(g), [&](int i) { return rows[i]->name; }, [&](int i) { return value(*rows[i]); });
  if (tab == static_cast<int>(SettingTab::Network)) drawNetworkState(g, end + 24);
  const bool choice = rows[list.picked]->kind == SettingInfo::Kind::Choice;
  ui::keyBar(g, "Back",
             choice                                       ? "Change"
             : rows[list.picked]->opens == Opens::SyncNow ? "Sync"
                                                          : "Open",
             "Prev tab", "Next tab");
}

void SettingsActivity::drawNetworkState(Gfx& g, int top) const {
  char when[32] = "never", b[48];
  const int64_t last = Store::getInt("lastSync");
  if (last) dates::moment(when, sizeof when, static_cast<time_t>(last));
  snprintf(b, sizeof b, "Last sync: %s", when);
  g.textIn(fonts::c500_28, ui::MARGIN, top, 34, Align::Left, b, Color::Black);
  const NetTask::Status s = netTask.status();
  if (!wifiStore.count()) {
    ui::paragraph(g, fonts::c500_32, ui::MARGIN, top + 50, ui::innerWidth(g), 40,
                  "Connect to Wi-Fi to get the calendar, standings and replays. Easiest with your phone.");
  } else if (s.state == NetTask::State::Idle && s.problem != Problem::None) {
    ui::problem(g, s.problem, top + 50);
  }
}
