#include "TyresActivity.h"

#include <stdio.h>
#include <string.h>

#include <algorithm>

#include "LapChartActivity.h"
#include "components/Ui.h"

void TyresActivity::onKey(Key k) {
  if (k == Key::Back) activities.back();
  if (k == Key::Confirm) replaceActivity<LapChartActivity>(playback);
}

static void bar(Gfx& g, int x, int y, int w, int h, char tyre) {
  if (w <= 0) return;
  switch (tyre) {
    case 'S':
      g.fill(x, y, w, h, Color::Black);
      break;
    case 'M':
      g.dither(x, y, w, h);
      break;
    case 'H':
      g.rect(x, y, w, h, w < 6 ? 1 : 3, Color::Black);
      break;
    default:  // intermediate, wet, unknown: stripes
      for (int i = 0; i < w; i += 7) g.fill(x + i, y, std::min(3, w - i), h, Color::Black);
  }
}

void TyresActivity::draw(Gfx& g) {
  const Race& r = *playback.race();
  char a[32], b[12];
  snprintf(a, sizeof a, "%s %d", r.entry.name, r.entry.year);
  snprintf(b, sizeof b, "%d laps", r.laps);
  ui::header(g, a, b, title(r), fonts::x900_72, 72);

  if (r.tyresKnown) {
    bool wet = false;
    for (int i = 0; i < r.drivers; i++) wet |= strpbrk(r.driver[i].stints, "IW") != nullptr;
    static const char* const NAME[] = {"Soft", "Medium", "Hard", "Wet"};
    int x = ui::MARGIN;
    for (int k = 0; k < (wet ? 4 : 3); k++) {
      bar(g, x, 136, 28, 18, "SMHW"[k]);
      x += 36 + 26 + g.textIn(fonts::c500_28, x + 36, 130, 30, Align::Left, NAME[k], Color::Black);
    }
  } else {
    g.textIn(fonts::c500_28, ui::MARGIN, 126, 34, Align::Left, "A gap is a pit stop", Color::Black);
  }

  const int top = 166, row = std::min((ui::bottom(g) - 3 - top) / std::max<int>(r.drivers, 1), 25);
  const int barX = 80, barW = ui::right(g) - barX, laps = std::max<int>(r.laps, 1);
  for (int i = 0; i < r.drivers; i++) {
    const int y = top + i * row;
    g.textIn(fonts::c700_25, ui::MARGIN, y, row, Align::Left, r.driver[i].code, Color::Black);
    int lap = 0;
    for (const char* s = r.driver[i].stints; *s;) {
      const char tyre = *s;
      char* next;
      const int n = static_cast<int>(strtol(s + 1, &next, 10));
      s = next;
      const int x0 = barX + barW * lap / laps, x1 = barX + barW * (lap + n) / laps;
      if (r.tyresKnown) {
        bar(g, x0, y + 4, x1 - x0 - 3, row - 7, tyre);
      } else {
        g.fill(x0, y + 4, std::max(x1 - x0 - 5, 2), row - 7, Color::Black);
      }
      lap += n;
    }
  }
  ui::keyBar(g, "Back", "Lap chart", "", "");
}
