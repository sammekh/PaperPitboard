#pragma once

#include <Season.h>
#include <stddef.h>
#include <time.h>

// Dates and times as text, in the user's time zone and clock style.
namespace dates {

tm local(time_t t);
const char* weekday(const tm& t);  // "Sunday"
const char* month(int index);      // 0 = "January"

void clock(char* out, size_t size, const tm& t);  // "15:00" or "3:00 pm"
void day(char* out, size_t size, const tm& t);    // "Sunday 7 March"
void moment(char* out, size_t size, time_t t);    // "Sun 7 Mar, 15:00"

// "5–7 March" or "30 Apr – 2 May": from Friday to the race, by the circuit's calendar.
void weekend(char* out, size_t size, const Round& r);

// The race's date by the circuit's calendar.
tm atCircuit(const Round& r);

}  // namespace dates
