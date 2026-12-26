#include "SleepScreen.h"

#include <HalClock.h>
#include <stdio.h>
#include <string.h>

#include "SeasonStore.h"
#include "Settings.h"
#include "components/Dates.h"
#include "components/Ui.h"

// Midnights between two moments, by the user's calendar.
static int daysBetween(time_t from, time_t to) {
  const auto dayStart = [](time_t t) {
    tm d = dates::local(t);
    d.tm_hour = 12;  // noon: safe from summer time changes
    d.tm_min = d.tm_sec = 0;
    d.tm_isdst = -1;
    return mktime(&d);
  };
  return static_cast<int>((dayStart(to) - dayStart(from) + 43200) / 86400);
}

void SleepScreen::draw(Gfx& g) {
  const auto style = static_cast<SleepStyle>(settings.sleepScreen);
  const Season& season = seasonStore.season();
  const time_t now = HalClock::now();
  const int next = nextRound(season, now);
  const bool dark = style == SleepStyle::CountdownDark;
  g.clear(dark ? Color::Black : Color::White);
  if (style == SleepStyle::Blank) return;
  const Color ink = dark ? Color::White : Color::Black;
  const Round& r = season.round[next < 0 ? season.rounds - 1 : next];

  constexpr int EDGE = 28;
  const int right = g.width() - EDGE, bottom = g.height() - 24;
  ui::track(g, trackByKey(r.circuitKey), 44, 34, g.width() - 88, bottom - 268, 10, ink, true);

  char b[40];
  int room = right - EDGE;  // for the name, left of the number
  if (next >= 0) {
    const int days = now ? daysBetween(now, r.start()) : -1;
    const char* unit = "days to go";
    snprintf(b, sizeof b, "%d", days);
    if (days < 0) snprintf(b, sizeof b, "--");
    if (days == 1) unit = "day to go";
    if (days == 0) unit = "race day";
    const Font& f = strlen(b) > 2 ? fonts::x900_124 : fonts::x900_220;
    g.textIn(f, right, bottom - 208, 168, Align::Right, b, ink);
    g.textIn(fonts::c500_32, right, bottom - 40, 40, Align::Right, unit, ink);
    room -= Gfx::textWidth(f, b) + 16;
    dates::day(b, sizeof b, dates::local(r.start()));
  } else {
    snprintf(b, sizeof b, "The %d season is over", season.year);
  }
  g.textIn(fonts::c500_32, EDGE, bottom - 40, 40, Align::Left, b, ink);
  const Font& f = Gfx::textWidth(fonts::x900_76, r.name) <= room   ? fonts::x900_76
                  : Gfx::textWidth(fonts::x900_60, r.name) <= room ? fonts::x900_60
                                                                   : fonts::c700_34;
  g.textIn(f, EDGE, bottom - 112, 72, Align::Left, r.name, ink);
}

uint32_t SleepScreen::validForS() {
  const time_t now = HalClock::now();
  if (!now || static_cast<SleepStyle>(settings.sleepScreen) == SleepStyle::Blank) return 0;
  tm t = dates::local(now);
  t.tm_mday++;
  t.tm_hour = 0;
  t.tm_min = 5;  // the sleep clock isn't exact
  t.tm_sec = 0;
  t.tm_isdst = -1;
  const time_t then = mktime(&t);
  return then > now ? static_cast<uint32_t>(then - now) : 86400;
}
