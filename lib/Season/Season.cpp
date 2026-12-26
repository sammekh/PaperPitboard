#include "Season.h"

#include <string.h>

int nextRound(const Season& s, time_t now) {
  for (int i = 0; i < s.rounds; i++)
    if (s.round[i].start() + RACE_LENGTH_S > now) return i;
  return -1;
}

const char* shortTeamName(const char* name) {
  static const char* const SHORT[][2] = {{"RB F1 Team", "Racing Bulls"},
                                         {"Alpine F1 Team", "Alpine"},
                                         {"Haas F1 Team", "Haas"},
                                         {"Cadillac F1 Team", "Cadillac"}};
  for (const auto& s : SHORT)
    if (strcmp(name, s[0]) == 0) return s[1];
  return name;
}
