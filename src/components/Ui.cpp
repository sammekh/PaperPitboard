#include "Ui.h"

#include <stdio.h>
#include <string.h>

#include <algorithm>

void ui::keyBar(Gfx& g, const char* k1, const char* k2, const char* k3, const char* k4) {
  const char* const k[] = {k1, k2, k3, k4};
  const int top = bottom(g), w = g.width() / 4;
  g.fill(0, top, g.width(), 3, Color::Black);
  for (int i = 0; i < 4; i++)
    g.textIn(fonts::c700_27, i * w + w / 2, top + 3, KEY_BAR - 3, Align::Center, k[i], Color::Black);
}

int ui::header(Gfx& g, const char* left, const char* rightText, const char* title, const Font& font, int lineHeight) {
  g.textIn(fonts::c500_28, MARGIN, 18, 36, Align::Left, left, Color::Black);
  g.textIn(fonts::c500_28, right(g), 18, 36, Align::Right, rightText, Color::Black);
  const Font& f = Gfx::textWidth(font, title) <= innerWidth(g) ? font : fonts::x900_60;
  textFit(g, f, MARGIN, 54, innerWidth(g), lineHeight, Align::Left, title, Color::Black);
  return 54 + lineHeight;
}

void ui::banner(Gfx& g, const char* left, const char* rightText, const char* title, int top) {
  g.fill(0, top, g.width(), BANNER, Color::Black);
  g.textIn(fonts::c500_28, MARGIN, top + 10, 34, Align::Left, left, Color::White);
  g.textIn(fonts::c500_28, right(g), top + 10, 34, Align::Right, rightText, Color::White);
  textFit(g, fonts::x900_60, MARGIN, top + 44, innerWidth(g), 56, Align::Left, title, Color::White);
}

void ui::battery(Gfx& g, int top, int percent) {
  if (percent < 0) return;
  percent = std::min(percent, 100);
  constexpr int W = 40, H = 20, KNOB = 4;
  const int x = right(g) - W - KNOB, y = top + (36 - H) / 2;
  g.rect(x, y, W, H, 2, Color::Black);
  g.fill(x + W, y + 5, KNOB, H - 10, Color::Black);
  constexpr int FULL = W - 8;
  g.fill(x + 4, y + 4, std::max(FULL * percent / 100, 2), H - 8, Color::Black);
  char b[8];
  snprintf(b, sizeof b, "%d%%", percent);
  g.textIn(fonts::c500_28, x - 8, top, 36, Align::Right, b, Color::Black);
}

// ---------------------------------------------------------------- text

// The next line of at most w pixels, copied to line. Returns the rest of the text.
static const char* takeLine(const Font& f, int w, const char* s, char (&line)[96]) {
  int fit = 0;
  for (int k = 1; k < static_cast<int>(sizeof line); k++) {
    if (s[k] && s[k] != ' ') continue;
    memcpy(line, s, k);
    line[k] = '\0';
    if (fit && Gfx::textWidth(f, line) > w) break;
    fit = k;
    if (!s[k]) break;
  }
  if (!fit) fit = static_cast<int>(strnlen(s, sizeof line - 1));
  memcpy(line, s, fit);
  line[fit] = '\0';
  s += fit;
  while (*s == ' ') s++;
  return s;
}

int ui::paragraph(Gfx& g, const Font& f, int x, int top, int w, int lineHeight, const char* s, Color c) {
  char line[96];
  int n = 0;
  for (; *s; n++) {
    s = takeLine(f, w, s, line);
    g.textIn(f, x, top + n * lineHeight, lineHeight, Align::Left, line, c);
  }
  return n;
}

int ui::countLines(const Font& f, int w, const char* s) {
  char line[96];
  int n = 0;
  for (; *s; n++) s = takeLine(f, w, s, line);
  return n;
}

void ui::textFit(Gfx& g, const Font& f, int x, int top, int w, int lineHeight, Align a, const char* s, Color c) {
  char b[100];
  snprintf(b, sizeof b - 4, "%s", s);
  size_t n = strlen(b);
  while (n && Gfx::textWidth(f, b) > w) {
    do n--;
    while (n && (static_cast<unsigned char>(b[n]) & 0xC0) == 0x80);  // whole letters
    while (n && b[n - 1] == ' ') n--;
    strcpy(b + n, "\u2026");
  }
  g.textIn(f, x, top, lineHeight, a, b, c);
}

// ---------------------------------------------------------------- pictures

void ui::track(Gfx& g, const Track* t, int x, int y, int w, int h, int thick, Color c, bool upright) {
  static Point16 p[TRACK_POINTS];
  const Point16* o = outlineOf(t);
  const int tw = upright ? TRACK_H : TRACK_W, th = upright ? TRACK_W : TRACK_H;
  const float s = std::min(static_cast<float>(w - thick) / tw, static_cast<float>(h - thick) / th);
  const float ox = x + (w - tw * s) / 2, oy = y + (h - th * s) / 2;
  for (int i = 0; i < TRACK_POINTS; i++) {
    const float u = upright ? TRACK_H - o[i].y : o[i].x, v = upright ? o[i].x : o[i].y;
    p[i] = {static_cast<int16_t>(ox + u * s + 0.5f), static_cast<int16_t>(oy + v * s + 0.5f)};
  }
  g.polyline(p, TRACK_POINTS, true, thick, c);
}

void ui::problem(Gfx& g, Problem p, int top) {
  const ProblemText& t = textOf(p);
  const int n = paragraph(g, fonts::c700_34, MARGIN, top, innerWidth(g), 42, t.what);
  paragraph(g, fonts::c500_32, MARGIN, top + n * 42 + 16, innerWidth(g), 40, t.todo);
}

// ---------------------------------------------------------------- lists

void ui::List::step(int d) {
  if (count) picked = (picked + d + count) % count;
}

void ui::List::page(int d) {
  if (count) picked = std::clamp(picked + d * perPage, 0, count - 1);
}

void ui::List::row(Gfx& g, int y, const char* label, const char* value, bool on) {
  const Color fg = on ? Color::White : Color::Black;
  const int x = MARGIN - 10, w = g.width() - 2 * x;
  if (on) g.fill(x, y, w, ROW, Color::Black);
  const int inner = w - 24;
  int used = 0;
  if (value) {
    used = std::min(Gfx::textWidth(fonts::c700_29, value), inner * 6 / 10);
    textFit(g, fonts::c700_29, x + w - 12, y, inner * 6 / 10, ROW, Align::Right, value, fg);
    used += 16;
  }
  textFit(g, fonts::c500_32, x + 12, y, inner - used, ROW, Align::Left, label, fg);
}

void ui::List::pageNumber(Gfx& g, int end) const {
  char b[24];
  snprintf(b, sizeof b, "Page %d of %d", picked / perPage + 1, (count + perPage - 1) / perPage);
  g.textIn(fonts::c500_28, g.width() / 2, end - 34, 32, Align::Center, b, Color::Black);
}
