#include "Gfx.h"

#include <string.h>

void Gfx::begin(uint8_t* frameBuffer, int panelWidth, int panelHeight) {
  fb = frameBuffer;
  panelW = panelWidth;
  panelH = panelHeight;
}

void Gfx::clear(Color c) { memset(fb, c == Color::White ? 0xFF : 0x00, panelW / 8 * panelH); }

// Portrait (x, y) is panel (y, panelH - 1 - x).
void Gfx::pixel(int x, int y, Color c) {
  if (x < 0 || y < 0 || x >= width() || y >= height()) return;
  uint8_t& b = fb[(panelH - 1 - x) * (panelW / 8) + (y >> 3)];
  const uint8_t m = 0x80 >> (y & 7);
  if (c == Color::White) {
    b |= m;
  } else {
    b &= ~m;
  }
}

// A portrait column is a panel row, so whole bytes can be filled.
void Gfx::vline(int x, int y, int h, Color c) {
  if (x < 0 || x >= width()) return;
  if (y < 0) {
    h += y;
    y = 0;
  }
  if (y + h > height()) h = height() - y;
  if (h <= 0) return;
  uint8_t* row = &fb[(panelH - 1 - x) * (panelW / 8)];
  const int end = y + h;
  const auto put = [&](int p) {
    const uint8_t m = 0x80 >> (p & 7);
    if (c == Color::White) {
      row[p >> 3] |= m;
    } else {
      row[p >> 3] &= ~m;
    }
  };
  while (y < end && (y & 7)) put(y++);
  if (const int bytes = (end - y) >> 3; bytes > 0) {
    memset(&row[y >> 3], c == Color::White ? 0xFF : 0x00, bytes);
    y += bytes * 8;
  }
  while (y < end) put(y++);
}

void Gfx::fill(int x, int y, int w, int h, Color c) {
  for (int i = 0; i < w; i++) vline(x + i, y, h, c);
}

void Gfx::rect(int x, int y, int w, int h, int t, Color c) {
  fill(x, y, w, t, c);
  fill(x, y + h - t, w, t, c);
  fill(x, y, t, h, c);
  fill(x + w - t, y, t, h, c);
}

void Gfx::dither(int x, int y, int w, int h) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      if (((x + i) ^ (y + j)) & 1) pixel(x + i, y + j, Color::Black);
}

void Gfx::disc(int cx, int cy, int r, Color c) {
  for (int dx = -r; dx <= r; dx++) {
    int h = 0;
    while ((h + 1) * (h + 1) + dx * dx <= r * r) h++;
    vline(cx + dx, cy - h, 2 * h + 1, c);
  }
}

void Gfx::line(int x0, int y0, int x1, int y1, int thick, Color c) {
  const int r = thick / 2;
  const int dx = x1 - x0, dy = y1 - y0;
  const int adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
  const int steps = adx > ady ? adx : ady;
  const int every = r > 2 ? r / 2 : 1;  // overlapping discs give a smooth, even stroke
  for (int k = 0; k <= steps; k += every)
    disc(x0 + dx * k / (steps ? steps : 1), y0 + dy * k / (steps ? steps : 1), r, c);
  disc(x1, y1, r, c);
}

void Gfx::polyline(const Point16* p, int n, bool closed, int thick, Color c) {
  const int segments = closed ? n : n - 1;
  for (int i = 0; i < segments; i++) {
    const Point16 &a = p[i], &b = p[(i + 1) % n];
    line(a.x, a.y, b.x, b.y, thick, c);
  }
}

// UTF-8 to a code point (1 to 3 bytes: the Basic Multilingual Plane).
static uint16_t nextCodePoint(const char*& s) {
  const auto* p = reinterpret_cast<const unsigned char*>(s);
  uint16_t cp = *p++;
  if (cp >= 0xC0 && cp < 0xE0 && (p[0] & 0xC0) == 0x80) {
    cp = static_cast<uint16_t>((cp & 0x1F) << 6 | (p[0] & 0x3F));
    p += 1;
  } else if (cp >= 0xE0 && cp < 0xF0 && (p[0] & 0xC0) == 0x80 && (p[1] & 0xC0) == 0x80) {
    cp = static_cast<uint16_t>((cp & 0x0F) << 12 | (p[0] & 0x3F) << 6 | (p[1] & 0x3F));
    p += 2;
  }
  s = reinterpret_cast<const char*>(p);
  return cp;
}

static const Glyph& glyphOf(const Font& f, uint16_t cp) {
  int lo = 0, hi = f.count - 1;
  while (lo <= hi) {
    const int mid = (lo + hi) / 2;
    if (f.glyphs[mid].cp == cp) return f.glyphs[mid];
    if (f.glyphs[mid].cp < cp) {
      lo = mid + 1;
    } else {
      hi = mid - 1;
    }
  }
  return f.glyphs[0];  // the space: characters the font doesn't have leave a gap
}

int Gfx::textWidth(const Font& f, const char* s) {
  int w = 0;
  while (*s) w += glyphOf(f, nextCodePoint(s)).adv;
  return w;
}

int Gfx::text(const Font& f, int x, int y, Align a, const char* s, Color c) {
  if (a != Align::Left) {
    const int w = textWidth(f, s);
    x -= a == Align::Center ? w / 2 : w;
  }
  const int x0 = x;
  while (*s) {
    const Glyph& g = glyphOf(f, nextCodePoint(s));
    const uint8_t* bits = f.bits + g.off;
    const int stride = (g.w + 7) / 8;
    for (int r = 0; r < g.h; r++)
      for (int k = 0; k < g.w; k++)
        if (bits[r * stride + (k >> 3)] & (0x80 >> (k & 7))) pixel(x + g.dx + k, y + g.dy + r, c);
    x += g.adv;
  }
  return x - x0;
}

int Gfx::baseline(const Font& f, int top, int lineHeight) {
  return top + (lineHeight - (f.ascent + f.descent)) / 2 + f.ascent;
}

int Gfx::textIn(const Font& f, int x, int top, int lineHeight, Align a, const char* s, Color c) {
  return text(f, x, baseline(f, top, lineHeight), a, s, c);
}
