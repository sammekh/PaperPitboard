#include "KeyboardActivity.h"

#include <stdio.h>

#include "components/Ui.h"

const char* KeyboardActivity::letters() const {
  if (symbols) return "1234567890!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~";
  return shift ? "1234567890QWERTYUIOPASDFGHJKL-ZXCVBNM_.@" : "1234567890qwertyuiopasdfghjkl-zxcvbnm_.@";
}

void KeyboardActivity::press() {
  tooShort = false;
  if (row < ROWS - 1) {
    if (static_cast<int>(text.size()) < most) text += letters()[row * COLUMNS + column];
    return;
  }
  switch (column) {
    case Shift:
      shift = !shift;
      symbols = false;
      break;
    case Symbols:
      symbols = !symbols;
      break;
    case Space:
      if (static_cast<int>(text.size()) < most) text += ' ';
      break;
    case Delete:
      if (!text.empty()) text.pop_back();
      break;
    case Enter:
      tooShort = static_cast<int>(text.size()) < least && (least == 1 || !text.empty());
      if (!tooShort) done(text.c_str());
      break;
  }
}

void KeyboardActivity::onKey(Key k) {
  const int before = columns();
  switch (k) {
    case Key::Back:
      activities.back();
      break;
    case Key::Confirm:
      press();
      break;
    case Key::Left:
      column = (column + columns() - 1) % columns();
      break;
    case Key::Right:
      column = (column + 1) % columns();
      break;
    case Key::Up:
      row = (row + ROWS - 1) % ROWS;
      break;
    case Key::Down:
      row = (row + 1) % ROWS;
      break;
    default:
      break;
  }
  if (columns() != before) column = column * columns() / before;  // stay below or above
}

void KeyboardActivity::draw(Gfx& g) {
  char b[24];
  snprintf(b, sizeof b, "%d / %d", static_cast<int>(text.size()), most);
  const int top = ui::header(g, about.c_str(), b, title) + 16;

  // The text, its end if it is long.
  g.rect(ui::MARGIN, top, ui::innerWidth(g), 72, 3, Color::Black);
  const char* s = text.c_str();
  const std::string cursor = "_";
  while (Gfx::textWidth(fonts::c500_32, (s + cursor).c_str()) > ui::innerWidth(g) - 28) s++;
  g.textIn(fonts::c500_32, ui::MARGIN + 14, top, 72, Align::Left, (s + cursor).c_str(), Color::Black);
  if (tooShort) {
    snprintf(b, sizeof b, least == 1 ? "Enter a name" : "At least %d letters", least);
    g.textIn(fonts::c700_29, ui::MARGIN, top + 80, 40, Align::Left, b, Color::Black);
  }

  constexpr int KEY = 74;
  const int keys = ui::bottom(g) - ROWS * KEY - 14, x0 = 14, w = (g.width() - 2 * x0) / COLUMNS;
  for (int r = 0; r < ROWS - 1; r++)
    for (int c = 0; c < COLUMNS; c++) {
      const bool on = r == row && c == column;
      const int x = x0 + c * w, y = keys + r * KEY;
      const char one[] = {letters()[r * COLUMNS + c], '\0'};
      if (on) g.fill(x + 2, y + 2, w - 4, KEY - 4, Color::Black);
      g.textIn(fonts::c500_46, x + w / 2, y, KEY, Align::Center, one, on ? Color::White : Color::Black);
    }
  const char* const wide[] = {shift ? "abc" : "ABC", symbols ? "abc" : "#+=", "Space", "Delete", "Done"};
  const int ww = (g.width() - 2 * x0) / 5, y = keys + (ROWS - 1) * KEY;
  for (int c = 0; c < 5; c++) {
    const bool on = row == ROWS - 1 && c == column;
    const int x = x0 + c * ww;
    if (on) {
      g.fill(x + 3, y + 3, ww - 6, KEY - 6, Color::Black);
    } else {
      g.rect(x + 3, y + 3, ww - 6, KEY - 6, 2, Color::Black);
    }
    g.textIn(fonts::c700_29, x + ww / 2, y, KEY, Align::Center, wide[c], on ? Color::White : Color::Black);
  }
  ui::keyBar(g, "Cancel", row == ROWS - 1 ? "Press" : "Type", "Left", "Right");
}
