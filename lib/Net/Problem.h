#pragma once

#include <stdint.h>

// Everything that can go wrong between the device and the internet. Each has
// one text for the screens, in Problem.cpp: what happened, and what to do.
enum class Problem : uint8_t {
  None,
  NoNetworkSaved,
  NetworkNotFound,
  WrongPassword,
  JoinFailed,
  NoInternet,
  NoClock,
  Busy,
  LiveSession,
  ServiceDown,
  NotFound,
  BadAnswer,
  OutOfMemory,
  SeasonNotOut,
  NoRaces,
  NoLapTimes,
  Cancelled,  // not shown: something else was asked for
};

struct ProblemText {
  const char* what;
  const char* todo;
};

const ProblemText& textOf(Problem p);
