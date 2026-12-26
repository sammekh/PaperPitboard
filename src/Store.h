#pragma once

#include <stddef.h>
#include <stdint.h>

// Values kept in flash, in our own section ("pitboard") of the partition the
// device's firmwares share. Nothing outside it is ever written, and it is never
// formatted: if it can't be opened as it is, the firmware runs without saving.
namespace Store {

void begin();
bool works();

bool getByte(const char* key, uint8_t& v);
void setByte(const char* key, uint8_t v);
int64_t getInt(const char* key);  // 0 if absent
void setInt(const char* key, int64_t v);
bool getText(const char* key, char* out, size_t size);
void setText(const char* key, const char* v);
// Returns the size stored, 0 if absent or larger than size.
size_t getBlob(const char* key, void* out, size_t size);
void setBlob(const char* key, const void* data, size_t size);  // unchanged data costs no write

}  // namespace Store
