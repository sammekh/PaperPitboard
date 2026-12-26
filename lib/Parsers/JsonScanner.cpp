#include "JsonScanner.h"

#include "Text.h"

void JsonScanner::restart() {
  key[0] = '\0';
  len = depth = unicode = unicodeDigits = 0;
  inString = escaped = haveValue = done = false;
  onRestart();
}

void JsonScanner::put(char c) {
  if (len < static_cast<int>(sizeof str) - 1) str[len++] = c;
}

void JsonScanner::putCodePoint(int cp) {
  if (cp < 0x80) {
    put(static_cast<char>(cp));
  } else if (cp < 0x800) {
    put(static_cast<char>(0xC0 | cp >> 6));
    put(static_cast<char>(0x80 | (cp & 0x3F)));
  } else {
    put(static_cast<char>(0xE0 | cp >> 12));
    put(static_cast<char>(0x80 | (cp >> 6 & 0x3F)));
    put(static_cast<char>(0x80 | (cp & 0x3F)));
  }
}

void JsonScanner::feed(const char* p, size_t n) {
  for (size_t i = 0; i < n; i++) {
    const char c = p[i];
    if (inString) {
      if (unicodeDigits) {
        unicode = unicode * 16 + (c <= '9' ? c - '0' : (c | 32) - 'a' + 10);
        if (--unicodeDigits == 0) putCodePoint(unicode & 0xFFFF);
      } else if (escaped) {
        escaped = false;
        if (c == 'u') {
          unicodeDigits = 4;
          unicode = 0;
        } else {
          put(c == 'n' || c == 't' || c == 'r' ? ' ' : c);
        }
      } else if (c == '\\') {
        escaped = true;
      } else if (c == '"') {
        inString = false;
        haveValue = true;
        str[len] = '\0';
      } else {
        put(c);
      }
      continue;
    }
    switch (c) {
      case '"':
        inString = true;
        len = 0;
        break;
      case ':':
        copyText(key, str);
        haveValue = false;
        break;
      case '{':
      case '[':
        depth++;
        haveValue = false;
        if (c == '{') onObjectStart(key);
        break;
      case ',':
      case '}':
      case ']':
        if (haveValue) onValue(key, str);
        haveValue = false;
        if (c == '}') onObjectEnd();
        if (c != ',' && --depth == 0) done = true;
        break;
      default:
        break;
    }
  }
}
