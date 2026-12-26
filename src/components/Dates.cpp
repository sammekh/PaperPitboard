#include "Dates.h"

#include <stdio.h>

#include "Settings.h"

static const char* const WEEKDAYS[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char* const MONTHS[] = {"January", "February", "March",     "April",   "May",      "June",
                                     "July",    "August",   "September", "October", "November", "December"};

tm dates::local(time_t t) {
  tm out;
  localtime_r(&t, &out);
  return out;
}

const char* dates::weekday(const tm& t) { return WEEKDAYS[t.tm_wday]; }
const char* dates::month(int i) { return MONTHS[i]; }

void dates::clock(char* out, size_t size, const tm& t) {
  if (settings.clock12) {
    snprintf(out, size, "%d:%02d %s", t.tm_hour % 12 ? t.tm_hour % 12 : 12, t.tm_min, t.tm_hour < 12 ? "am" : "pm");
  } else {
    snprintf(out, size, "%02d:%02d", t.tm_hour, t.tm_min);
  }
}

void dates::day(char* out, size_t size, const tm& t) {
  snprintf(out, size, "%s %d %s", WEEKDAYS[t.tm_wday], t.tm_mday, MONTHS[t.tm_mon]);
}

void dates::moment(char* out, size_t size, time_t when) {
  const tm t = local(when);
  char c[12];
  clock(c, sizeof c, t);
  snprintf(out, size, "%.3s %d %.3s, %s", WEEKDAYS[t.tm_wday], t.tm_mday, MONTHS[t.tm_mon], c);
}

tm dates::atCircuit(const Round& r) {
  const time_t t = r.start() + r.utcOffset * 60;
  tm out;
  gmtime_r(&t, &out);
  return out;
}

void dates::weekend(char* out, size_t size, const Round& r) {
  const time_t last = r.start() + r.utcOffset * 60, first = last - 2 * 86400;
  tm a, z;
  gmtime_r(&first, &a);
  gmtime_r(&last, &z);
  if (a.tm_mon == z.tm_mon) {
    snprintf(out, size, "%d\u2013%d %s", a.tm_mday, z.tm_mday, MONTHS[z.tm_mon]);
  } else {
    snprintf(out, size, "%d %.3s \u2013 %d %.3s", a.tm_mday, MONTHS[a.tm_mon], z.tm_mday, MONTHS[z.tm_mon]);
  }
}
