#include "HomeActivity.h"

#include <HalClock.h>
#include <HalPower.h>
#include <stdio.h>
#include <string.h>

#include "SeasonStore.h"
#include "Settings.h"
#include "activities/calendar/CalendarActivity.h"
#include "activities/replay/RaceListActivity.h"
#include "activities/settings/SettingsActivity.h"
#include "activities/standings/StandingsActivity.h"
#include "activities/weekend/WeekendActivity.h"
#include "components/Dates.h"
#include "components/Ui.h"

static constexpr int STATUS = 14, ROUND = 62, NAME = 100;  // the rows at the top

// The race on show: the next one, or the last if the season is over.
static int shownRound() {
  const int n = nextRound(seasonStore.season(), HalClock::now());
  return n < 0 ? seasonStore.season().rounds - 1 : n;
}

void HomeActivity::onKey(Key k) {
  switch (k) {
    case Key::Back:
      openActivity<WeekendActivity>(shownRound());
      break;
    case Key::Confirm:
      openActivity<CalendarActivity>(shownRound());
      break;
    case Key::Left:
      openActivity<StandingsActivity>();
      break;
    case Key::Right:
      openActivity<RaceListActivity>();
      break;
    case Key::Up:
    case Key::Down:
      openActivity<SettingsActivity>();
      break;
    default:
      break;
  }
}

bool HomeActivity::tick(uint32_t) {  // the countdown moves once a minute
  return HalClock::now() / 60 != shownMinute;
}

void HomeActivity::draw(Gfx& g) {
  const time_t now = HalClock::now();
  shownMinute = static_cast<long>(now / 60);
  const Season& season = seasonStore.season();
  const int i = shownRound();
  const Round& r = season.round[i];
  const int w = g.width(), right = ui::right(g);
  char b[48];

  if (now) {
    dates::moment(b, sizeof b, now);
    g.textIn(fonts::c700_29, ui::MARGIN, STATUS, 36, Align::Left, b, Color::Black);
  }
  if (settings.showBattery) ui::battery(g, STATUS, power.battery());

  snprintf(b, sizeof b, "Round %d of %d", i + 1, season.rounds);
  const int x = ui::MARGIN + g.textIn(fonts::c500_28, ui::MARGIN, ROUND, 36, Align::Left, b, Color::Black) + 18;
  if (r.sprint) {
    const int tag = Gfx::textWidth(fonts::c700_27, "Sprint") + 20;
    g.fill(x, ROUND + 2, tag, 32, Color::Black);
    g.textIn(fonts::c700_27, x + tag / 2, ROUND + 2, 32, Align::Center, "Sprint", Color::White);
  }

  const Font& big = Gfx::textWidth(fonts::x900_124, r.name) <= ui::innerWidth(g)  ? fonts::x900_124
                    : Gfx::textWidth(fonts::x900_96, r.name) <= ui::innerWidth(g) ? fonts::x900_96
                                                                                  : fonts::x900_76;
  g.textIn(big, ui::MARGIN, NAME, 104, Align::Left, r.name, Color::Black);

  const int band = ui::bottom(g) - 212, date = band - 52;
  ui::track(g, trackByKey(r.circuitKey), 34, NAME + 112, w - 68, date - NAME - 116, 10, Color::Black);

  if (nextRound(season, now) < 0) {
    seasonOver(g);
  } else {
    const tm t = dates::local(r.start());
    dates::day(b, sizeof b, t);
    g.textIn(fonts::c700_34, ui::MARGIN, date, 52, Align::Left, b, Color::Black);
    if (r.estimated) {
      snprintf(b, sizeof b, "Time TBC");
    } else {
      dates::clock(b, sizeof b, t);
    }
    g.textIn(fonts::c700_34, right, date, 52, Align::Right, b, Color::Black);
    countdown(g, band, now ? static_cast<long>(r.start() - now) : -1);
  }
  ui::keyBar(g, "Weekend", "Calendar", "Stats", "Replay");
}

// secondsLeft < 0 without a clock or while the race runs.
void HomeActivity::countdown(Gfx& g, int top, long left) {
  const int w = g.width(), column = w / 3;
  g.fill(0, top, w, 212, Color::Black);
  if (left < 0 && HalClock::now()) {
    g.textIn(fonts::x900_124, w / 2, top + 30, 150, Align::Center, "Lights out", Color::White);
    return;
  }
  const long value[] = {left / 86400, left % 86400 / 3600, left % 3600 / 60};
  static const char* const LABEL[] = {"days", "hours", "mins"};
  for (int c = 0; c < 3; c++) {
    char b[8];
    snprintf(b, sizeof b, left < 0 ? "--" : "%ld", value[c]);
    const int x = c * column + column / 2;
    if (c) g.fill(c * column - 1, top, 3, 212, Color::White);
    g.textIn(strlen(b) > 2 ? fonts::x900_124 : fonts::x900_180, x, top + 15, 146, Align::Center, b, Color::White);
    g.textIn(fonts::c500_28, x, top + 161, 36, Align::Center, LABEL[c], Color::White);
  }
}

void HomeActivity::seasonOver(Gfx& g) {
  const int band = ui::bottom(g) - 212;
  char b[40];
  snprintf(b, sizeof b, "The %d season is over", seasonStore.season().year);
  g.textIn(fonts::c700_34, ui::MARGIN, band - 52, 52, Align::Left, b, Color::Black);
  g.fill(0, band, g.width(), 212, Color::Black);
  snprintf(b, sizeof b, "%d", seasonStore.season().year + 1);
  g.textIn(fonts::x900_84, ui::MARGIN, band + 16, 84, Align::Left, b, Color::White);
  ui::paragraph(g, fonts::c500_32, ui::MARGIN, band + 108, ui::innerWidth(g), 40,
                "The next calendar appears here by itself once it is published.", Color::White);
}
