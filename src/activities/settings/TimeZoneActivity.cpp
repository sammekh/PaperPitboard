#include "TimeZoneActivity.h"

#include <HalClock.h>
#include <TimeZones.h>
#include <stdio.h>
#include <string.h>

#include "Settings.h"
#include "components/Dates.h"

static size_t regionLength(const char* zone) { return strcspn(zone, "/"); }
static bool sameRegion(const char* a, const char* b) {
  const size_t n = regionLength(a);
  return n == regionLength(b) && strncmp(a, b, n) == 0;
}

void TimeZoneActivity::onEnter() {
  int n = 0, at = 0;
  for (int i = 0; i < TIME_ZONE_COUNT && n < MAX_ROWS; i++) {
    const char* z = TIME_ZONES[i].name;
    if (!TIME_ZONES[i].listed) continue;
    if (region ? !sameRegion(z, region) : n && sameRegion(z, TIME_ZONES[zone[n - 1]].name)) continue;
    if (region ? strcmp(z, settings.timeZone) == 0 : sameRegion(z, settings.timeZone)) at = n;
    zone[n++] = static_cast<uint16_t>(i);
  }
  list.begin(n);
  list.picked = at;
}

void TimeZoneActivity::onKey(Key k) {
  switch (k) {
    case Key::Back:
      activities.back();
      break;
    case Key::Confirm: {
      const char* z = TIME_ZONES[zone[list.picked]].name;
      if (!region && z[regionLength(z)]) {
        openActivity<TimeZoneActivity>(z);
      } else {
        settings.setTimeZone(z);
        activities.backTo("Settings");
      }
      break;
    }
    case Key::Left:
      list.page(-1);
      break;
    case Key::Right:
      list.page(1);
      break;
    case Key::Up:
      list.step(-1);
      break;
    case Key::Down:
      list.step(1);
      break;
    default:
      break;
  }
}

const char* TimeZoneActivity::label(int i) {
  const char* z = TIME_ZONES[zone[i]].name;
  if (region) {
    snprintf(text, sizeof text, "%s", z + regionLength(z) + 1);
  } else {
    snprintf(text, sizeof text, "%.*s", static_cast<int>(regionLength(z)), z);
  }
  for (char* p = text; *p; p++)
    if (*p == '_') *p = ' ';
  return text;
}

void TimeZoneActivity::draw(Gfx& g) {
  char now[24] = "", title[24] = "Time zone";
  if (const time_t t = HalClock::now()) {
    char c[12];
    dates::clock(c, sizeof c, dates::local(t));
    snprintf(now, sizeof now, "Now %s", c);
  }
  if (region) snprintf(title, sizeof title, "%.*s", static_cast<int>(regionLength(region)), region);
  const int top = ui::header(g, region ? "Time zone" : "Settings", now, title) + 16;
  list.draw(
      g, top, ui::bottom(g), [&](int i) { return label(i); },
      [&](int i) -> const char* {
        const char* z = TIME_ZONES[zone[i]].name;
        const bool on = region ? strcmp(z, settings.timeZone) == 0 : sameRegion(z, settings.timeZone);
        return on ? "in use" : nullptr;
      });
  ui::keyBar(g, "Back", region ? "Use" : "Open", "Page up", "Page down");
}
