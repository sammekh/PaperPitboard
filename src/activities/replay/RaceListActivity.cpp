#include "RaceListActivity.h"

#include <HalClock.h>
#include <Race.h>
#include <stdio.h>

#include <algorithm>

#include "ReplayActivity.h"
#include "SeasonStore.h"
#include "components/Dates.h"
#include "components/Ui.h"
#include "network/RaceLoader.h"

using State = RaceLoader::State;

static constexpr int BOX = 12, BOX_HEIGHT = 56;  // the season on top
static constexpr int BELOW = BOX + BOX_HEIGHT + 12;
static constexpr int ROW = 54;  // of the open list

static const char* contents(int year) {
  return year >= FIRST_OPENF1_YEAR  ? "Laps, tyres and flags"
         : year >= FIRST_FLAGS_YEAR ? "Laps, pit stops and flags"
         : year >= FIRST_STOPS_YEAR ? "Laps and pit stops"
                                    : "Laps only";
}

int RaceListActivity::newest() {
  const Season& s = seasonStore.season();
  const bool begun = HalClock::now() > s.round[0].start() + RACE_LENGTH_S;
  return begun ? s.year : s.year - 1;
}

int RaceListActivity::seasons() { return newest() - FIRST_YEAR + 1; }

void RaceListActivity::onEnter() {
  // The one looked at last is still loaded.
  year = raceLoader.year() ? raceLoader.year() : newest();
  raceLoader.requestList(year);
}

void RaceListActivity::onResume() { raceLoader.requestList(year); }  // again only if it is hours old

bool RaceListActivity::tick(uint32_t) {
  if (!raceLoader.poll()) return false;
  // To "Retry". An open list stays open.
  if (raceLoader.listState() == State::Failed && focus == Focus::Season) focus = Focus::Races;
  return true;
}

bool RaceListActivity::preventAutoSleep() const { return raceLoader.listState() == State::Loading; }

// ---------------------------------------------------------------- keys

void RaceListActivity::onKey(Key k) {
  if (focus == Focus::SeasonList) {
    onListKey(k);
  } else if (k == Key::Back) {
    activities.back();
  } else if (focus == Focus::Season) {
    if (k == Key::Confirm) {
      pickedSeason = std::clamp(newest() - year, 0, seasons() - 1);
      focus = Focus::SeasonList;
    } else if (k == Key::Up || k == Key::Down) {
      focus = Focus::Races;
      const int count = raceLoader.list().count;
      if (k == Key::Up && count) grid.picked = count - 1;
      if (k == Key::Down) grid.picked = 0;
    }
  } else {
    moveInRaces(k);
  }
}

void RaceListActivity::onListKey(Key k) {
  switch (k) {
    case Key::Back:
      focus = Focus::Season;
      break;
    case Key::Confirm:
      focus = Focus::Races;
      if (year != newest() - pickedSeason) grid.picked = 0;
      year = newest() - pickedSeason;
      raceLoader.requestList(year);
      break;
    case Key::Up:
    case Key::Down:
      pickedSeason = (pickedSeason + (k == Key::Up ? -1 : 1) + seasons()) % seasons();
      break;
    case Key::Left:
    case Key::Right:
      pickedSeason = std::clamp(pickedSeason + (k == Key::Left ? -10 : 10), 0, seasons() - 1);
      break;
    default:
      break;
  }
}

void RaceListActivity::moveInRaces(Key k) {
  const bool ready = raceLoader.listState() == State::Ready;
  const int count = ready ? raceLoader.list().count : 0;
  const int row = grid.picked / Grid::COLUMNS, lastRow = count ? (count - 1) / Grid::COLUMNS : 0;
  if ((k == Key::Up && row == 0) || (k == Key::Down && row >= lastRow)) {
    focus = Focus::Season;
  } else if (k != Key::Confirm) {
    grid.move(k, count);
  } else if (ready) {
    openActivity<ReplayActivity>(grid.picked);
  } else if (raceLoader.listState() == State::Failed) {
    raceLoader.retry();
  }
}

// ---------------------------------------------------------------- drawing

void RaceListActivity::draw(Gfx& g) {
  drawSeason(g);
  const State state = raceLoader.listState();
  const int top = BELOW + 48;
  if (focus == Focus::SeasonList) {
    drawSeasonList(g);
    ui::keyBar(g, "Cancel", "Select", "Page up", "Page down");
  } else {
    if (state == State::Ready) {
      drawRaces(g);
    } else if (state == State::Failed) {
      ui::problem(g, raceLoader.problem(), top);
    } else {
      const char* text = raceLoader.progressText();
      ui::paragraph(g, fonts::c700_34, ui::MARGIN, top, ui::innerWidth(g), 42,
                    text[0] ? text : "Loading the season...");
    }
    if (focus == Focus::Season) {
      ui::keyBar(g, "Back", "Season", "", "");
    } else {
      const bool ready = state == State::Ready;
      ui::keyBar(g, "Back",
                 ready                    ? "Watch"
                 : state == State::Failed ? "Retry"
                                          : "",
                 ready ? "Left" : "", ready ? "Right" : "");
    }
  }
}

// A triangle, 2 * h wide, that points down or up.
static void arrow(Gfx& g, int cx, int y, int h, bool down, Color c) {
  for (int i = 0; i < h; i++) g.hline(cx - (h - i), down ? y + i : y + h - 1 - i, 2 * (h - i), c);
}

// The closed box: black while it is the one the keys work on.
void RaceListActivity::drawSeason(Gfx& g) const {
  const bool on = focus == Focus::Season;
  const Color c = on ? Color::White : Color::Black;
  const int w = ui::innerWidth(g), right = ui::right(g);
  if (on) {
    g.fill(ui::MARGIN, BOX, w, BOX_HEIGHT, Color::Black);
  } else {
    g.rect(ui::MARGIN, BOX, w, BOX_HEIGHT, 3, Color::Black);
  }
  char b[12];
  snprintf(b, sizeof b, "%d", focus == Focus::SeasonList ? newest() - pickedSeason : year);
  g.textIn(fonts::x700_44, ui::MARGIN + 16, BOX, BOX_HEIGHT, Align::Left, b, c);
  arrow(g, right - 28, BOX + BOX_HEIGHT / 2 - 6, 12, focus != Focus::SeasonList, c);
  if (focus != Focus::SeasonList)
    g.textIn(fonts::c500_28, right - 56, BOX, BOX_HEIGHT, Align::Right, contents(year), c);
}

void RaceListActivity::drawSeasonList(Gfx& g) const {
  const int top = BOX + BOX_HEIGHT - 3, x = ui::MARGIN, w = ui::innerWidth(g);
  const int rows = std::min((ui::bottom(g) - 12 - top - 6) / ROW, seasons());
  const int first = std::clamp(pickedSeason - rows / 2, 0, seasons() - rows);
  g.rect(x, top, w, rows * ROW + 6, 3, Color::Black);
  for (int i = 0; i < rows; i++) {
    const int s = first + i, y = top + 3 + i * ROW;
    const bool on = s == pickedSeason;
    const Color c = on ? Color::White : Color::Black;
    if (on) g.fill(x + 3, y, w - 6, ROW, Color::Black);
    char b[12];
    snprintf(b, sizeof b, "%d", newest() - s);
    g.textIn(fonts::x700_44, x + 16, y, ROW, Align::Left, b, c);
    g.textIn(fonts::c500_28, x + w - 56, y, ROW, Align::Right, contents(newest() - s), c);
    // More above or below.
    if (i == 0 && first > 0) arrow(g, x + w - 28, y + ROW / 2 - 5, 10, false, c);
    if (i == rows - 1 && first + rows < seasons()) arrow(g, x + w - 28, y + ROW / 2 - 5, 10, true, c);
  }
}

void RaceListActivity::drawRaces(Gfx& g) {
  char a[24], b[32];
  const RaceList& races = raceLoader.list();
  grid.picked = std::min<int>(grid.picked, races.count - 1);
  if (focus == Focus::Races) {
    const RaceEntry& e = races.race[grid.picked];
    snprintf(a, sizeof a, "Race %d of %d", grid.picked + 1, races.count);
    snprintf(b, sizeof b, "%d %s", e.day, dates::month(e.month - 1));
    ui::banner(g, a, b, e.name, BELOW);
  } else {
    snprintf(a, sizeof a, "%d race%s", races.count, races.count == 1 ? "" : "s");
    g.textIn(fonts::x900_60, ui::MARGIN, BELOW, ui::BANNER, Align::Left, a, Color::Black);
  }
  grid.draw(
      g, races.count, 6,
      [&](int i, int x, int y, int w, int h, Color c) {
        const RaceEntry& r = races.race[i];
        ui::track(g, r.track, x + 10, y + 6, w - 20, h - 37, 4, c);
        snprintf(b, sizeof b, "%d %.3s", r.day, dates::month(r.month - 1));
        g.textIn(fonts::c700_26, x + w / 2, y + h - 30, 28, Align::Center, b, c);
      },
      BELOW, focus == Focus::Races);
}
