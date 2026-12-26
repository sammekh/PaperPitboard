#include "PhoneSetupActivity.h"

#include <qrcodegen.h>
#include <stdio.h>

#include <memory>

#include "components/Ui.h"

using State = NetTask::State;

void PhoneSetupActivity::onKey(Key k) {
  if (k != Key::Back) return;
  netTask.stopSetup();
  activities.back();
}

bool PhoneSetupActivity::tick(uint32_t) {
  const NetTask::Status s = netTask.status();
  if (s.changes == seen) return false;
  seen = s.changes;
  if (s.state < State::SetupStarts) activities.back();  // finished, or closed itself
  return true;
}

// Returns where the space below begins.
int PhoneSetupActivity::qrCode(Gfx& g, int top, int size, const char* text) {
  constexpr int LENGTH = qrcodegen_BUFFER_LEN_FOR_VERSION(6);
  const std::unique_ptr<uint8_t[]> qr(new uint8_t[LENGTH]), work(new uint8_t[LENGTH]);
  if (!qrcodegen_encodeText(text, work.get(), qr.get(), qrcodegen_Ecc_MEDIUM, 1, 6, qrcodegen_Mask_AUTO, true))
    return top;
  const int n = qrcodegen_getSize(qr.get()), dot = size / n, left = (g.width() - n * dot) / 2;
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++)
      if (qrcodegen_getModule(qr.get(), x, y)) g.fill(left + x * dot, top + y * dot, dot, dot, Color::Black);
  return top + n * dot;
}

void PhoneSetupActivity::draw(Gfx& g) {
  const NetTask::Status s = netTask.status();
  const int x = ui::MARGIN, top = ui::header(g, "Settings", "", "Phone setup");
  if (s.state <= State::SetupStarts) {
    g.textIn(fonts::c700_34, x, top + 60, 42, Align::Left, "Starting\u2026", Color::Black);
    ui::keyBar(g, "Cancel", "", "", "");
    return;
  }
  g.textIn(fonts::c500_28, x, top + 10, 34, Align::Left, "1. Scan this with your phone's camera.", Color::Black);
  // Neither name nor password has characters that would need escaping.
  char b[80];
  snprintf(b, sizeof b, "WIFI:T:WPA;S:%s;P:%s;;", s.setupName, s.setupPassword);
  int y = qrCode(g, top + 58, 272, b) + 14;
  const auto row = [&](const char* label, const char* value) {
    g.textIn(fonts::c500_28, x, y, 40, Align::Left, label, Color::Black);
    g.textIn(fonts::c700_32, x + 126, y, 40, Align::Left, value, Color::Black);
    y += 40;
  };
  row("Network", s.setupName);
  row("Password", s.setupPassword);
  y += 8;
  ui::paragraph(g, fonts::c500_28, x, y, ui::innerWidth(g), 34, "2. A page opens. Pick your Wi-Fi there.");

  constexpr int BAND = 83;
  const int band = ui::bottom(g) - BAND;
  g.fill(0, band, g.width(), BAND, Color::Black);
  switch (s.state) {
    case State::SetupPhone:
      snprintf(b, sizeof b, "Phone connected. If no page opens, go to 192.168.4.1 in its browser.");
      break;
    case State::SetupTrying:
      snprintf(b, sizeof b, "Connecting to %s\u2026", s.name);
      break;
    case State::SetupFailed:
      snprintf(b, sizeof b, "%s", textOf(s.problem).what);
      break;
    case State::SetupDone:
      snprintf(b, sizeof b, "All set: connected to %s.", s.name);
      break;
    default:
      snprintf(b, sizeof b, "Waiting for your phone\u2026");
  }
  const int lines = ui::countLines(fonts::c700_27, ui::innerWidth(g), b);
  ui::paragraph(g, fonts::c700_27, x, band + (BAND - lines * 34) / 2, ui::innerWidth(g), 34, b, Color::White);
  ui::keyBar(g, "Cancel", "", "", "");
}
