#include "IsoTime.h"

#include <stdio.h>
#include <string.h>

int64_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const int yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return static_cast<int64_t>(era) * 146097 + doe - 719468;
}

int64_t isoToMs(const char* s) {
  int y, mo, d, h, mi, se;
  if (sscanf(s, "%d-%d-%d%*c%d:%d:%d", &y, &mo, &d, &h, &mi, &se) != 6) return 0;
  int64_t ms = (daysFromCivil(y, mo, d) * 86400 + h * 3600 + mi * 60 + se) * 1000LL;
  if (strlen(s) > 19 && s[19] == '.') {
    int frac = 0, k = 0;
    for (const char* p = s + 20; k < 3 && *p >= '0' && *p <= '9'; p++, k++) frac = frac * 10 + (*p - '0');
    while (k++ < 3) frac *= 10;
    ms += frac;
  }
  return ms;
}
