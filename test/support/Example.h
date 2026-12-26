#pragma once

#include <string>

#include "FileSource.h"

// Made-up answers in the format of the two services: a season and its races with
// invented drivers. No real data, so nothing here is under anybody's licence.
namespace example {

constexpr int CARS = 20, LAPS = 30;
constexpr int SESSION = 9001;  // the first race of 2026, on circuit_key 63 (Bahrain)

std::string code(int car);  // "AAB"
int number(int car);        // on the car

// 2026: the list of races, and one race from OpenF1. Car 3 retires after 12 laps,
// everybody stops once; a safety car, a red flag, yellow flags.
void addOpenF1(FileSource& s);

// 2011: the same from Jolpica-F1, a hundred laps at a time.
void addJolpica(FileSource& s);

// A whole season's calendar on OpenF1: four weekends, the second with a sprint, and tests.
void addCalendar(FileSource& s, int year);

// Standings after a round: points for the first is 250.5.
void addStandings(FileSource& s, int year, int round);

}  // namespace example
