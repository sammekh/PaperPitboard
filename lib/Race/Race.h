#pragma once

#include <Flags.h>
#include <Tracks.h>
#include <stdint.h>
#include <stdlib.h>

#include <memory>

constexpr int MAX_DRIVERS = 26;
constexpr int MAX_LAPS = 100;

constexpr int FIRST_YEAR = 2000;         // lap times start here
constexpr int FIRST_STOPS_YEAR = 2011;   // pit stops
constexpr int FIRST_FLAGS_YEAR = 2021;   // safety cars and flags (until 2022 built in: F1Data/Flags)
constexpr int FIRST_OPENF1_YEAR = 2023;  // tyres; before it everything comes from Jolpica-F1

// A race in a season's list.
struct RaceEntry {
  int key;        // OpenF1's session_key, or year * 100 + round before 2023
  char name[20];  // "Abu Dhabi"
  int64_t start;  // as planned, ms since 1970; 0 before 2023
  uint16_t year;
  uint8_t month, day;
  const Track* track;  // nullptr: a circuit new to the table
};

struct Driver {
  char code[4];          // "VER"
  char name[22];         // "Verstappen"
  char stints[44];       // "M18H40": tyre (S M H I W, ? unknown) and laps
  uint8_t laps;          // completed
  const uint32_t* line;  // line[k]: when lap k ended, ms since the start; line[0] = 0
};

struct FreeDeleter {
  void operator()(void* p) const { free(p); }
};
template <class T>
using Buffer = std::unique_ptr<T[], FreeDeleter>;  // may be null: check after makeBuffer

template <class T>
Buffer<T> makeBuffer(size_t n) {
  return Buffer<T>(static_cast<T*>(calloc(n, sizeof(T))));
}

// One race, as RaceFetcher leaves it: about 8 KB. Nothing is kept on the device.
struct Race {
  RaceEntry entry{};
  uint8_t laps = 0;  // race distance
  uint8_t drivers = 0;
  uint8_t events = 0;
  bool tyresKnown = false, stopsKnown = false, flagsKnown = false;
  Buffer<Driver> driver;   // in finishing order
  Buffer<uint32_t> lines;  // the times all driver[].line point into
  Buffer<RaceEvent> event;
};
