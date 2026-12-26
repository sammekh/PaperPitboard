#include "LapChartActivity.h"

#include <stdio.h>

#include <algorithm>

#include "TyresActivity.h"
#include "components/Ui.h"

void LapChartActivity::onKey(Key k) {
  switch (k) {
    case Key::Back:
      activities.back();
      break;
    case Key::Confirm:
      if (playback.race()->stopsKnown) replaceActivity<TyresActivity>(playback);
      break;
    case Key::Left:
    case Key::Up:
      playback.followFinisher(-1);
      break;
    case Key::Right:
    case Key::Down:
      playback.followFinisher(1);
      break;
    default:
      break;
  }
}

void LapChartActivity::draw(Gfx& g) {
  const Race& r = *playback.race();
  const int n = r.drivers, picked = playback.chartDriver();
  char a[40], b[40];
  snprintf(a, sizeof a, "%s %d", r.entry.name, r.entry.year);
  snprintf(b, sizeof b, "%d  %s", picked + 1, r.driver[picked].name);
  ui::header(g, a, b, "Lap chart", fonts::x900_72, 72);

  // place[driver * laps + lap]: by the time they ended the lap.
  const Buffer<uint8_t> place = makeBuffer<uint8_t>(n * r.laps);
  const Buffer<Point16> pts = makeBuffer<Point16>(r.laps);
  if (!place || !pts) return;
  for (int k = 0; k < r.laps; k++) {
    uint8_t order[MAX_DRIVERS];
    int m = 0;
    for (int i = 0; i < n; i++)
      if (r.driver[i].laps > k) order[m++] = static_cast<uint8_t>(i);
    std::stable_sort(order, order + m, [&](int x, int y) { return r.driver[x].line[k + 1] < r.driver[y].line[k + 1]; });
    for (int p = 0; p < m; p++) place[order[p] * r.laps + k] = static_cast<uint8_t>(p);
  }

  const int top = 148, gap10 = std::min((ui::bottom(g) - 21 - top) * 10 / std::max(n - 1, 1), 262);
  const int x0 = 78, x1 = g.width() - 78;
  const auto y = [&](int p) { return top + p * gap10 / 10; };
  for (const bool bold : {false, true}) {  // the field thin, then the picked driver on top
    for (int i = 0; i < n; i++) {
      const int m = r.driver[i].laps;
      if ((i == picked) != bold || m < 2) continue;
      for (int k = 0; k < m; k++)
        pts[k] = {static_cast<int16_t>(x0 + k * (x1 - x0) / std::max(r.laps - 1, 1)),
                  static_cast<int16_t>(y(place[i * r.laps + k]))};
      if (bold) g.polyline(pts.get(), m, false, 13, Color::White);
      g.polyline(pts.get(), m, false, bold ? 7 : 1, Color::Black);
    }
  }
  for (int i = 0; i < n; i++) {  // names: after the first lap on the left, at the finish on the right
    const Color fg = i == picked ? Color::White : Color::Black;
    const int first = y(r.driver[i].laps ? place[i * r.laps] : i), last = y(i);
    if (i == picked) {
      g.fill(18, first - 13, 53, 26, Color::Black);
      g.fill(g.width() - 71, last - 13, 53, 26, Color::Black);
    }
    g.text(fonts::c700_25, 66, first + 9, Align::Right, r.driver[i].code, fg);
    g.text(fonts::c700_25, g.width() - 66, last + 9, Align::Left, r.driver[i].code, fg);
  }
  ui::keyBar(g, "Back", TyresActivity::title(r), "Up", "Down");
}
