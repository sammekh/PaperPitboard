#pragma once

#include <stddef.h>
#include <string.h>

// Copies as much as fits and never leaves half a UTF-8 letter at the end.
template <size_t N>
void copyText(char (&to)[N], const char* from) {
  size_t n = strlen(from);
  if (n > N - 1) {
    n = N - 1;
    while (n && (from[n] & 0xC0) == 0x80) n--;
  }
  memmove(to, from, n);
  to[n] = '\0';
}
