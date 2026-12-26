#pragma once

#include <stdint.h>

#include "Font.h"

// 1-bit drawing in portrait: (0, 0) is top left with the keys at the bottom.
// Screens take their sizes from width() and height(), never from fixed numbers,
// so another panel only needs a HAL.

enum class Color : uint8_t { Black, White };
enum class Align : uint8_t { Left, Center, Right };

struct Point16 {
  int16_t x, y;
};

class Gfx {
 public:
  // The panel's own buffer: landscape rows of panelWidth / 8 bytes, leftmost
  // pixel in the top bit, 1 = white. Both sizes in pixels; the width a multiple of 8.
  void begin(uint8_t* frameBuffer, int panelWidth, int panelHeight);

  int width() const { return panelH; }
  int height() const { return panelW; }

  void clear(Color c);
  void pixel(int x, int y, Color c);
  void fill(int x, int y, int w, int h, Color c);
  void rect(int x, int y, int w, int h, int thick, Color c);  // outline
  void hline(int x, int y, int w, Color c) { fill(x, y, w, 1, c); }
  void vline(int x, int y, int h, Color c);
  void dither(int x, int y, int w, int h);  // 50 % grey
  void disc(int cx, int cy, int r, Color c);
  void line(int x0, int y0, int x1, int y1, int thick, Color c);
  void polyline(const Point16* pts, int n, bool closed, int thick, Color c);  // round joins

  // Text with its baseline at y. Returns the width drawn.
  int text(const Font& f, int x, int y, Align a, const char* s, Color c);
  // Text set in a line box: from top, lineHeight high.
  int textIn(const Font& f, int x, int top, int lineHeight, Align a, const char* s, Color c);

  static int textWidth(const Font& f, const char* s);
  static int baseline(const Font& f, int top, int lineHeight);

 private:
  uint8_t* fb = nullptr;
  int panelW = 0, panelH = 0;
};
