#include "JoinActivity.h"

#include <Text.h>
#include <string.h>

#include "WifiStore.h"
#include "activities/util/KeyboardActivity.h"
#include "components/Ui.h"
#include "network/NetTask.h"

JoinActivity::JoinActivity(const char* n, Password from) : from(from) { copyText(network, n); }

void JoinActivity::onEnter() {
  WifiStore::Network saved = {};
  if (from == Password::Ask) {
    ask();
  } else {
    if (from == Password::Saved) wifiStore.find(network, saved);
    join(saved.password);
    memset(&saved, 0, sizeof saved);
  }
}

void JoinActivity::ask() {
  step = Step::Asking;
  typed = false;
  openActivity<KeyboardActivity>("Password", network, 63, 8, [this](const char* text) {
    typed = true;
    join(text);
    activities.back();
  });
}

void JoinActivity::onResume() {
  if (step == Step::Asking && !typed) activities.back();  // cancelled
}

void JoinActivity::join(const char* password) {
  step = Step::Joining;
  netTask.join(network, password);
}

bool JoinActivity::tick(uint32_t) {
  if (step != Step::Joining) return false;
  const NetTask::Status s = netTask.status();
  if (s.state == NetTask::State::Joining) return false;
  problem = s.problem;
  step = s.state == NetTask::State::Syncing || problem == Problem::None ? Step::Joined : Step::Failed;
  return true;
}

void JoinActivity::onKey(Key k) {
  if (step == Step::Joined) {
    if (k == Key::Back || k == Key::Confirm) activities.backTo("Settings");
  } else if (step == Step::Failed) {
    if (k == Key::Back) activities.back();
    if (k == Key::Confirm) ask();
  }
}

void JoinActivity::draw(Gfx& g) {
  const int top = ui::header(g, "Add a network", "", network) + 60, w = ui::innerWidth(g);
  switch (step) {
    case Step::Failed:
      ui::problem(g, problem, top);
      ui::keyBar(g, "Back", "Password", "", "");
      break;
    case Step::Joined: {
      const int n = ui::paragraph(g, fonts::c700_34, ui::MARGIN, top, w, 42, "Connected and saved.");
      ui::paragraph(g, fonts::c500_32, ui::MARGIN, top + n * 42 + 16, w, 40,
                    "The calendar and the standings are being updated now.");
      ui::keyBar(g, "", "Done", "", "");
      break;
    }
    default:
      ui::paragraph(g, fonts::c700_34, ui::MARGIN, top, w, 42, "Connecting\u2026");
      ui::keyBar(g, "", "", "", "");
  }
}
