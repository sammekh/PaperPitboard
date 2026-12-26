#pragma once

#include <Gfx.h>
#include <HalInput.h>

#include <algorithm>

#include "Ui.h"

// Four columns of cells below a banner: the calendar, a season's races. Left and Right go to the next cell, Up and Down
// to the next row.
class Grid {
 public:
  static constexpr int COLUMNS = 4;

  int picked = 0;

  void move(Key k, int count) {
    const int d = k == Key::Left ? -1 : k == Key::Right ? 1 : k == Key::Up ? -COLUMNS : k == Key::Down ? COLUMNS : 0;
    if (count) picked = std::clamp(picked + d, 0, count - 1);
  }

  // cell(i, x, y, w, h, color) draws one, on black if it is the picked one. bannerTop:
  // where the banner above begins.
  template <class Cell>
  void draw(Gfx& g, int count, int fewestRows, Cell cell, int bannerTop = 0, bool showPicked = true) const {
    const int rows = std::max((count + COLUMNS - 1) / COLUMNS, fewestRows);
    const int w = (g.width() - 8) / COLUMNS, top = bannerTop + ui::BANNER + 2, h = (ui::bottom(g) - top) / rows;
    for (int i = 0; i < count; i++) {
      const int x = 4 + i % COLUMNS * w, y = top + i / COLUMNS * h;
      const bool on = showPicked && i == picked;
      if (on) g.fill(x, y, w, h, Color::Black);
      cell(i, x, y, w, h, on ? Color::White : Color::Black);
    }
  }
};
