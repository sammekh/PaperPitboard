#pragma once

#include <functional>
#include <string>

#include "activities/Activity.h"

// Types a text with the keys: the arrows pick a letter, Confirm enters it.
class KeyboardActivity : public Activity {
 public:
  using Done = std::function<void(const char* text)>;

  // about: small text on top. Texts of 1 to least - 1 letters are refused
  // (Wi-Fi passwords); none at all is fine unless least is 1.
  KeyboardActivity(const char* title, const char* about, int most, int least, Done done)
      : title(title), about(about), most(most), least(least), done(std::move(done)) {}

  const char* name() const override { return "Keyboard"; }
  void onKey(Key k) override;
  void draw(Gfx& g) override;

 private:
  static constexpr int ROWS = 5, COLUMNS = 10;  // the last row: five wide keys
  enum Wide { Shift, Symbols, Space, Delete, Enter };

  const char* letters() const;  // four rows of ten
  int columns() const { return row == ROWS - 1 ? 5 : COLUMNS; }
  void press();

  const char* title;
  std::string about, text;
  int most, least;
  Done done;
  int row = 1, column = 0;
  bool shift = false, symbols = false, tooShort = false;
};
