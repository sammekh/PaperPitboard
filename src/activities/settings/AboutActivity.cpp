#include "AboutActivity.h"

#include <HalSystem.h>
#include <stdio.h>

#include "components/Ui.h"

void AboutActivity::onKey(Key k) {
  if (k == Key::Back) activities.back();
}

void AboutActivity::draw(Gfx& g) {
  char b[40];
  snprintf(b, sizeof b, "Version %s", HalSystem::version());
  int y = ui::header(g, "Settings", b, "PaperPitboard", fonts::x900_76) + 14;
  const int x = ui::MARGIN, w = ui::innerWidth(g);
  const auto part = [&](const char* title, const char* text) {
    if (title) {
      g.textIn(fonts::c700_29, x, y, 34, Align::Left, title, Color::Black);
      y += 34;
    }
    y += 32 * ui::paragraph(g, fonts::c500_28, x, y, w, 32, text) + 16;
  };
  part(nullptr,
       "Free and open source firmware, own code under the MIT licence. Unofficial and not associated in any way with "
       "the Formula 1 companies, the FIA, the teams or Xteink. F1, FORMULA ONE, FORMULA 1, GRAND PRIX and related "
       "marks are trade marks of Formula One Licensing B.V.");
  part("Data",
       "Calendar, laps, tyres and flags: OpenF1. Standings, and races before 2023: Jolpica-F1. Both under CC "
       "BY-NC-SA 4.0: no commercial use. Flags of 2021 and 2022: prepared with FastF1. Circuits: f1-circuits by "
       "bacinger.");
  part("Built with", "FreeInk SDK, Sofia Sans, QR Code generator by Nayuki.");
  ui::keyBar(g, "Back", "", "", "");
}
