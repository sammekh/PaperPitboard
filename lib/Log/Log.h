#pragma once

// Serial log lines, only in development builds (ENABLE_SERIAL_LOG).
// Never put a call with an effect inside the arguments: release builds drop them.

#ifdef ENABLE_SERIAL_LOG
extern "C" unsigned long millis();
void logPrint(const char* format, ...) __attribute__((format(printf, 1, 2)));  // lib/hal/HalSystem.cpp
#define PB_LOG(level, tag, fmt, ...) logPrint("%s (%lu) %s: " fmt "\n", level, millis(), tag, ##__VA_ARGS__)
#else
#define PB_LOG(level, tag, fmt, ...) \
  do {                               \
  } while (0)
#endif

#define LOG_INF(tag, fmt, ...) PB_LOG("I", tag, fmt, ##__VA_ARGS__)
#define LOG_ERR(tag, fmt, ...) PB_LOG("E", tag, fmt, ##__VA_ARGS__)
