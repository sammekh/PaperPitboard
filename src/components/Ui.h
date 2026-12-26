#pragma once

#include <Fonts.h>
#include <Gfx.h>
#include <Problem.h>
#include <Tracks.h>

// The pieces the screens share. All of them take their places from the size of
// the panel, so nothing here is made for one device.
namespace ui {

constexpr int MARGIN = 24;
constexpr int KEY_BAR = 63;  // height: a 3 px rule and the labels
constexpr int BANNER = 108;  // height of banner()

inline int right(const Gfx& g) { return g.width() - MARGIN; }
inline int bottom(const Gfx& g) { return g.height() - KEY_BAR; }  // of the space above the key bar
inline int innerWidth(const Gfx& g) { return g.width() - 2 * MARGIN; }

// What the four front keys do here; "" for one that does nothing.
void keyBar(Gfx& g, const char* k1, const char* k2, const char* k3, const char* k4);

// Two small texts on top and a large title. Returns where the space below begins.
int header(Gfx& g, const char* left, const char* rightText, const char* title, const Font& font = fonts::x900_84,
           int lineHeight = 84);

// The same in white on black, above a grid.
void banner(Gfx& g, const char* left, const char* rightText, const char* title, int top = 0);

// "87%" and a battery filled that far, on the right in a line 36 high. Nothing if it is
// unknown (-1).
void battery(Gfx& g, int top, int percent);

// Text in lines of at most w pixels, broken at spaces. Returns the number of lines.
int paragraph(Gfx& g, const Font& f, int x, int top, int w, int lineHeight, const char* s, Color c = Color::Black);
int countLines(const Font& f, int w, const char* s);

// Text in one line; what doesn't fit in w pixels becomes "…".
void textFit(Gfx& g, const Font& f, int x, int top, int w, int lineHeight, Align a, const char* s, Color c);

// A circuit's outline as large as it fits in a box, thick pixels wide.
void track(Gfx& g, const Track* t, int x, int y, int w, int h, int thick, Color c, bool upright = false);

// What went wrong, and what to do about it.
void problem(Gfx& g, Problem p, int top);

// Rows to pick from, the picked one black. Longer lists are shown in pages.
class List {
 public:
  static constexpr int ROW = 58;

  int picked = 0;

  void begin(int newCount) {
    count = newCount;
    if (picked >= count) picked = count > 0 ? count - 1 : 0;
  }
  void step(int d);  // up (-1) and down (1), from the end to the start
  void page(int d);  // a whole page
  int size() const { return count; }

  // Draws the rows of the picked one's page from top to end: label(i) on the left,
  // value(i) on the right (nullptr: none). Returns where the space below begins.
  template <class Label, class Value>
  int draw(Gfx& g, int top, int end, Label label, Value value) {
    perPage = (end - top - 34) / ROW;
    if (count <= (end - top) / ROW) perPage = (end - top) / ROW;
    if (perPage < 1) perPage = 1;
    const int first = picked / perPage * perPage;
    int y = top;
    for (int i = first; i < count && i < first + perPage; i++, y += ROW) row(g, y, label(i), value(i), i == picked);
    if (count > perPage) pageNumber(g, end);
    return y;
  }

 private:
  static void row(Gfx& g, int y, const char* label, const char* value, bool on);
  void pageNumber(Gfx& g, int end) const;

  int count = 0, perPage = 8;
};

}  // namespace ui
