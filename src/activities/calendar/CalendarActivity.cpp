#include "CalendarActivity.h"

#include <stdio.h>

#include "SeasonStore.h"
#include "activities/weekend/WeekendActivity.h"
#include "components/Dates.h"
#include "components/Ui.h"

void CalendarActivity::onKey(Key k) {
  if (k == Key::Back) {
    activities.back();
  } else if (k == Key::Confirm) {
    openActivity<WeekendActivity>(grid.picked);
  } else {
    grid.move(k, seasonStore.season().rounds);
  }
}

void CalendarActivity::draw(Gfx& g) {
  const Season& season = seasonStore.season();
  grid.picked = std::min<int>(grid.picked, season.rounds - 1);
  const Round& r = season.round[grid.picked];
  char a[24], b[40];
  snprintf(a, sizeof a, "Round %d", grid.picked + 1);
  dates::weekend(b, sizeof b, r);
  ui::banner(g, a, b, r.gp);

  grid.draw(g, season.rounds, 6, [&](int i, int x, int y, int w, int h, Color c) {
    const Round& cell = season.round[i];
    ui::track(g, trackByKey(cell.circuitKey), x + 10, y + 6, w - 20, h - 39, 4, c);
    const tm t = dates::atCircuit(cell);
    snprintf(b, sizeof b, "%d %.3s", t.tm_mday, dates::month(t.tm_mon));
    g.textIn(fonts::c700_26, x + w / 2, y + h - 31, 28, Align::Center, b, c);
  });
  ui::keyBar(g, "Back", "Open", "Left", "Right");
}
