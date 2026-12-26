#include "WeekendActivity.h"

#include <stdio.h>

#include <algorithm>

#include "SeasonStore.h"
#include "components/Dates.h"
#include "components/Ui.h"

void WeekendActivity::onKey(Key k) {
  const int last = seasonStore.season().rounds - 1;
  switch (k) {
    case Key::Back:
      activities.back();
      break;
    case Key::Confirm:
      activities.home();
      break;
    case Key::Left:
    case Key::Up:
      round = std::max(round - 1, 0);
      break;
    case Key::Right:
    case Key::Down:
      round = std::min(round + 1, last);
      break;
    default:
      break;
  }
}

void WeekendActivity::draw(Gfx& g) {
  const Season& season = seasonStore.season();
  round = std::min<int>(round, season.rounds - 1);  // a sync may have brought a shorter season
  const Round& r = season.round[round];
  const Track* track = trackByKey(r.circuitKey);
  const int left = ui::MARGIN, right = ui::right(g), w = ui::innerWidth(g);
  char b[48];

  snprintf(b, sizeof b, "Round %d of %d", round + 1, season.rounds);
  ui::header(g, b, track ? track->town : "", r.name);

  constexpr int ROW = 54;
  const int facts = ui::bottom(g) - 42, rows = facts - SESSIONS * ROW;
  ui::track(g, track, 44, 150, g.width() - 88, rows - 165, 10, Color::Black);

  static const char* const NORMAL[] = {"Practice 1", "Practice 2", "Practice 3", "Qualifying", "Race"};
  static const char* const SPRINT[] = {"Practice 1", "Sprint Qualifying", "Sprint", "Qualifying", "Race"};
  static constexpr int DAY[] = {-2, -2, -1, -1, 0};  // of a session without a time, from the race
  g.fill(left, rows - 3, w, 3, Color::Black);
  for (int s = 0; s < SESSIONS; s++) {
    const int y = rows + s * ROW;
    const bool race = s == RACE;
    const Color fg = race ? Color::White : Color::Black;
    if (race) g.fill(left, y, w, ROW, Color::Black);
    const bool known = r.session[s] && !(race && r.estimated);
    const tm t = dates::local(r.session[s] ? r.session[s] : r.start() + DAY[s] * 86400);
    snprintf(b, sizeof b, "%.3s", dates::weekday(t));
    const Font& f = race ? fonts::c700_32 : fonts::c500_32;
    g.textIn(f, left + 10, y, ROW, Align::Left, b, fg);
    g.textIn(f, left + 138, y, ROW, Align::Left, (r.sprint ? SPRINT : NORMAL)[s], fg);
    if (known) {
      dates::clock(b, sizeof b, t);
    } else {
      snprintf(b, sizeof b, "TBC");
    }
    g.textIn(fonts::c700_32, right - 10, y, ROW, Align::Right, b, fg);
  }

  if (track) {
    snprintf(b, sizeof b, "%d laps", track->laps);
    g.textIn(fonts::c500_28, left + 10, facts + 6, 32, Align::Left, b, Color::Black);
    snprintf(b, sizeof b, "%d.%03d km", track->metres / 1000, track->metres % 1000);
    g.textIn(fonts::c500_28, g.width() / 2, facts + 6, 32, Align::Center, b, Color::Black);
  }
  if (r.winner[0]) {
    snprintf(b, sizeof b, "%d: %s", r.winnerYear, r.winner);
    g.textIn(fonts::c500_28, right - 10, facts + 6, 32, Align::Right, b, Color::Black);
  }
  ui::keyBar(g, "Back", "Home", "Prev", "Next");
}
