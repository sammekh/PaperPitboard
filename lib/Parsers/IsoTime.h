#pragma once

#include <stdint.h>

// Days since 1970-01-01 of a date.
int64_t daysFromCivil(int year, int month, int day);

// "2026-12-06T13:03:31.436000+00:00" (or with a space, or "...Z"; always UTC) to
// ms since 1970; 0 if unreadable.
int64_t isoToMs(const char* s);
