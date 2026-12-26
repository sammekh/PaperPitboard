#include "HalClock.h"

#include <IsoTime.h>
#include <Log.h>
#include <Rtc.h>
#include <sys/time.h>

HalClock halClock;
static freeink::Rtc rtc;

void HalClock::begin() {
  found = rtc.begin();
  freeink::Rtc::DateTime d;
  if (!found || !rtc.now(d)) {
    LOG_ERR("CLK", "clock chip %s", found ? "not set yet" : "not answering");
    return;
  }
  const time_t utc = daysFromCivil(d.year, d.month, d.day) * 86400 + d.hour * 3600 + d.minute * 60 + d.second;
  const timeval tv = {.tv_sec = utc, .tv_usec = 0};
  settimeofday(&tv, nullptr);
  LOG_INF("CLK", "%04d-%02d-%02d %02d:%02d UTC", d.year, d.month, d.day, d.hour, d.minute);
}

time_t HalClock::now() {
  const time_t t = time(nullptr);
  return t > 1735689600 ? t : 0;  // before 2025: never set
}

void HalClock::saveSystemTime() {
  const time_t t = time(nullptr);
  tm utc;
  gmtime_r(&t, &utc);
  freeink::Rtc::DateTime d;
  d.year = utc.tm_year + 1900;
  d.month = utc.tm_mon + 1;
  d.day = utc.tm_mday;
  d.hour = utc.tm_hour;
  d.minute = utc.tm_min;
  d.second = utc.tm_sec;
  d.weekday = utc.tm_wday;
  const bool ok = found && rtc.set(d);
  if (!ok) LOG_ERR("CLK", "clock chip not set");
}
