#include "StandingsActivity.h"

#include <stdio.h>

#include <algorithm>

#include "SeasonStore.h"
#include "components/Ui.h"

void StandingsActivity::onKey(Key k) {
  switch (k) {
    case Key::Back:
      activities.back();
      break;
    case Key::Confirm:
      teams = !teams;
      page = 0;
      break;
    case Key::Left:
    case Key::Up:
      page = std::max(page - 1, 0);
      break;
    case Key::Right:
    case Key::Down:
      page = std::min(page + 1, pages - 1);
      break;
    default:
      break;
  }
}

void StandingsActivity::draw(Gfx& g) {
  const Standings& s = teams ? seasonStore.teams() : seasonStore.drivers();
  const Season& season = seasonStore.season();
  char a[32], b[32];
  // The year before's are final; this year's too after the last race.
  if (s.season < season.year || s.round >= season.rounds) {
    snprintf(a, sizeof a, "Final %d standings", s.season);
  } else {
    snprintf(a, sizeof a, "%d after round %d", s.season, s.round);
  }

  const int top = 152, space = ui::bottom(g) - top;
  // Teams fit on one page; drivers come nine at a time, larger.
  const int perPage = teams && s.count <= space / 52 ? space / 52 : space / 64;
  const int rowHeight = teams && s.count <= space / 52 ? 52 : 64;
  pages = std::max((s.count + perPage - 1) / perPage, 1);
  page = std::min(page, pages - 1);
  if (pages > 1) {
    snprintf(b, sizeof b, "Page %d of %d", page + 1, pages);
  } else {
    snprintf(b, sizeof b, "%d %s", s.count, teams ? "teams" : "drivers");
  }
  ui::header(g, a, b, teams ? "Teams" : "Drivers");

  const int most = s.count && s.row[0].points10 ? s.row[0].points10 : 1;
  const int right = ui::right(g), barX = ui::MARGIN + 48, barW = right - barX;
  for (int i = page * perPage; i < s.count && i < (page + 1) * perPage; i++) {
    const Standings::Row& r = s.row[i];
    const int y = top + i % perPage * rowHeight + (rowHeight - 46) / 2;
    const int base = Gfx::baseline(fonts::c700_34, y, 38);
    snprintf(b, sizeof b, "%d", i + 1);
    g.text(fonts::c500_32, ui::MARGIN, base, Align::Left, b, Color::Black);
    g.text(fonts::c700_34, barX, base, Align::Left, r.name, Color::Black);
    if (r.points10 % 10) {
      snprintf(b, sizeof b, "%d.%d", r.points10 / 10, r.points10 % 10);
    } else {
      snprintf(b, sizeof b, "%d", r.points10 / 10);
    }
    g.text(r.points10 % 10 ? fonts::c700_34 : fonts::x900_40, right, base, Align::Right, b, Color::Black);
    g.fill(barX, y + 38, barW * r.points10 / most, 8, Color::Black);
    g.hline(barX, y + 45, barW, Color::Black);
  }
  ui::keyBar(g, "Back", teams ? "Drivers" : "Teams", pages > 1 ? "Prev" : "", pages > 1 ? "Next" : "");
}
