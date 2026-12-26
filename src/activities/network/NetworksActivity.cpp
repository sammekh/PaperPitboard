#include "NetworksActivity.h"

#include <Text.h>
#include <stdio.h>

#include "ScanActivity.h"
#include "WifiStore.h"

void NetworksActivity::onKey(Key k) {
  WifiStore::Network n;
  if (asking) {
    if (k == Key::Confirm && wifiStore.get(list.picked, n)) wifiStore.forget(n.name);
    if (k == Key::Confirm || k == Key::Back) asking = false;
    return;
  }
  switch (k) {
    case Key::Back:
      activities.back();
      break;
    case Key::Confirm:
      openActivity<ScanActivity>();
      break;
    case Key::Left:
    case Key::Right:
      asking = wifiStore.count() > 0;
      break;
    case Key::Up:
      list.step(-1);
      break;
    case Key::Down:
      list.step(1);
      break;
    default:
      break;
  }
}

void NetworksActivity::draw(Gfx& g) {
  const int n = wifiStore.count();
  list.begin(n);
  char b[24];
  snprintf(b, sizeof b, "%d of %d saved", n, WifiStore::MAX);
  const int top = ui::header(g, "Settings", b, "Wi-Fi networks") + 20;
  WifiStore::Network net = {};
  if (asking) {
    wifiStore.get(list.picked, net);
    copyText(text, net.name);
    g.textIn(fonts::c700_34, ui::MARGIN, top + 30, 42, Align::Left, "Forget this network?", Color::Black);
    ui::textFit(g, fonts::c500_32, ui::MARGIN, top + 80, ui::innerWidth(g), 42, Align::Left, text, Color::Black);
    ui::keyBar(g, "Cancel", "Forget", "", "");
    return;
  }
  int y = list.draw(
      g, top, ui::bottom(g) - 90,
      [&](int i) {
        wifiStore.get(i, net);
        copyText(text, net.name);
        return text;
      },
      [](int i) { return i ? nullptr : "last used"; });
  if (!n) y = top + 20;
  ui::paragraph(g, fonts::c500_28, ui::MARGIN, y + 14, ui::innerWidth(g), 34,
                n ? "The last one used is tried first, then the others in range."
                  : "None yet. Add one here, or go back and use your phone.");
  ui::keyBar(g, "Back", "Add", n ? "Forget" : "", "");
}
