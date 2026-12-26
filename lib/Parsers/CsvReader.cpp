#include "CsvReader.h"

#include <string.h>

CsvReader::CsvReader(const char* const* columns, int n) : want(columns), wanted(n < MAX_COLUMNS ? n : MAX_COLUMNS) {}

void CsvReader::restart() {
  headerDone = quoted = false;
  len = fieldStart = fields = rowCount = 0;
  onRestart();
}

void CsvReader::endField() {
  // feed() leaves room for the zero of every field, even on an overlong line.
  if (len > LINE - 1) len = LINE - 1;
  line[len++] = '\0';
  if (fields < MAX_FIELDS) field[fields++] = static_cast<uint16_t>(fieldStart);
  fieldStart = len;
}

void CsvReader::endRow() {
  if (!headerDone) {
    for (int w = 0; w < wanted; w++) {
      column[w] = -1;
      for (int i = 0; i < fields; i++)
        if (strcmp(line + field[i], want[w]) == 0) column[w] = static_cast<int8_t>(i);
    }
    headerDone = true;
  } else if (fields > 1) {
    const char* v[MAX_COLUMNS];
    for (int w = 0; w < wanted; w++) v[w] = column[w] >= 0 && column[w] < fields ? line + field[column[w]] : "";
    rowCount++;
    onRow(v);
  }
  len = fieldStart = fields = 0;
}

void CsvReader::feed(const char* p, size_t n) {
  const int limit = LINE - MAX_FIELDS - 1;
  for (size_t i = 0; i < n; i++) {
    const char ch = p[i];
    if (quoted) {
      if (ch == '"') {
        quoted = false;
      } else if (len < limit) {
        line[len++] = ch;
      }
    } else if (ch == '"') {
      quoted = true;
    } else if (ch == ',') {
      endField();
    } else if (ch == '\n') {
      endField();
      endRow();
    } else if (ch != '\r' && len < limit) {
      line[len++] = ch;
    }
  }
}

bool CsvReader::finish() {
  if (quoted) return false;
  if (len || fields) {  // the last line had no line break
    endField();
    endRow();
  }
  return headerDone;
}
