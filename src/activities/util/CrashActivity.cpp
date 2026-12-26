#include "CrashActivity.h"

#include <HalSystem.h>
#include <stdio.h>

#include "components/Ui.h"

void CrashActivity::onKey(Key k) {
  if (k == Key::Confirm || k == Key::Back) activities.back();
}

void CrashActivity::draw(Gfx& g) {
  const HalSystem::Crash& c = HalSystem::crash();
  char b[64];
  int y = ui::header(g, "PaperPitboard", HalSystem::version(), "It restarted") + 20;
  const int x = ui::MARGIN, w = ui::innerWidth(g);
  y += 40 * ui::paragraph(g, fonts::c500_32, x, y, w, 40,
                          "Something went wrong and the device started again. Your settings are still there.") +
       20;
  if (c.inARow >= 3) {
    y += 40 * ui::paragraph(g, fonts::c700_32, x, y, w, 40,
                            "It happened several times in a row, so it won't sync by itself for now.") +
         20;
  }
  y += 34 * ui::paragraph(g, fonts::c500_28, x, y, w, 34,
                          "If it happens again, please report it on GitHub with a photo of this:") +
       14;

  g.fill(x, y, w, 3, Color::Black);
  y += 14;
  y += 34 * ui::paragraph(g, fonts::c700_27, x, y, w, 34, c.reason);
  snprintf(b, sizeof b, "Screen: %s", c.screen[0] ? c.screen : "unknown");
  g.textIn(fonts::c500_28, x, y, 34, Align::Left, b, Color::Black);
  snprintf(b, sizeof b, "At %08x from %08x", static_cast<unsigned>(c.pc), static_cast<unsigned>(c.ra));
  g.textIn(fonts::c500_28, x, y + 34, 34, Align::Left, b, Color::Black);
  ui::keyBar(g, "", "Continue", "", "");
}
