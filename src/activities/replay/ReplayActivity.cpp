#include "ReplayActivity.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>

#include "LapChartActivity.h"
#include "Settings.h"
#include "TyresActivity.h"
#include "components/Ui.h"
#include "network/RaceLoader.h"

using State = RaceLoader::State;

static constexpr uint32_t FRAME_MS = 1000;  // the panel needs half of it for a quick refresh
static constexpr int TOWER_ROW = 41;

bool ReplayActivity::loading() { return raceLoader.raceState() == State::Loading; }

void ReplayActivity::onEnter() {
  raceLoader.requestRace(index);
  if (raceLoader.race()) start();  // still there from last time
}

void ReplayActivity::start() {
  playback.set({static_cast<uint8_t>(settings.replayRate()), settings.flags != 0});
  playback.open(raceLoader.race());
  lastFrame = 0;
}

bool ReplayActivity::tick(uint32_t now) {
  if (!playback.race()) {
    if (!raceLoader.poll()) return false;
    if (raceLoader.race()) start();
    return true;
  }
  if (playback.paused) {
    lastFrame = 0;
    return false;
  }
  if (!lastFrame) lastFrame = now;
  const uint32_t passed = now - lastFrame;
  if (passed < FRAME_MS) return false;
  lastFrame = now;
  return playback.advance(std::min<uint32_t>(passed, 3 * FRAME_MS));
}

void ReplayActivity::onKey(Key k) {
  if (k == Key::Back) {
    activities.back();
    return;
  }
  if (!playback.race()) {
    if (k == Key::Confirm) {
      if (raceLoader.raceState() == State::Failed) raceLoader.retry();
      if (raceLoader.raceState() == State::None) raceLoader.requestRace(index);
    }
    return;
  }
  const int d = k == Key::Left || k == Key::Up ? -1 : 1;
  switch (k) {
    case Key::Confirm:
      if (playback.paused && playback.done()) playback.toStart();
      playback.paused = !playback.paused;
      break;
    case Key::Left:
    case Key::Right:
      if (!playback.paused) {
        playback.lap(d);
      } else if (k == Key::Right) {
        openActivity<LapChartActivity>(playback);
      } else if (playback.race()->stopsKnown) {
        openActivity<TyresActivity>(playback);
      }
      break;
    case Key::Up:
    case Key::Down:
      playback.follow(d);
      break;
    default:
      break;
  }
}

// ---------------------------------------------------------------- drawing

void ReplayActivity::drawWaiting(Gfx& g) const {
  const RaceEntry& e = raceLoader.requested();
  const State s = raceLoader.raceState();
  char a[16];
  snprintf(a, sizeof a, "Replay %d", e.year);
  const int top = ui::header(g, a, "", e.name) + 60;
  if (s == State::Loading) {
    ui::paragraph(g, fonts::c700_34, ui::MARGIN, top, ui::innerWidth(g), 42, raceLoader.progressText());
  } else {
    ui::problem(g, s == State::Failed ? raceLoader.problem() : Problem::Cancelled, top);
  }
  ui::keyBar(g, "Back", s == State::Loading ? "" : "Retry", "", "");
}

void ReplayActivity::draw(Gfx& g) {
  if (!playback.race()) {
    drawWaiting(g);
    return;
  }
  const Race& r = *playback.race();
  Car cars[MAX_DRIVERS];
  const int n = playback.standings(cars);

  // From the bottom up: five rows of the running order, the progress bar, the track.
  const int tower = ui::bottom(g) - 5 * TOWER_ROW - 40, bar = tower - 24, top = 86;
  drawHead(g, cars[0]);
  drawTrack(g, cars, n, top, bar - 2 - top);
  const int w = ui::innerWidth(g);
  g.rect(ui::MARGIN, bar, w, 16, 3, Color::Black);
  const uint32_t end = std::max<uint32_t>(playback.winnerTime(), 1);
  g.fill(ui::MARGIN, bar, static_cast<int>(static_cast<int64_t>(w) * std::min(playback.time(), end) / end), 16,
         Color::Black);
  drawTower(g, cars, n, tower);

  if (playback.paused) {
    ui::keyBar(g, "Back", "Play", TyresActivity::title(r), "Lap chart");
  } else {
    ui::keyBar(g, "Back", "Pause", "\u2013 Lap", "+ Lap");
  }
}

// The race, the flag and the lap.
void ReplayActivity::drawHead(Gfx& g, const Car& leader) const {
  const Race& r = *playback.race();
  char b[32];
  snprintf(b, sizeof b, "%s %d", r.entry.name, r.entry.year);
  g.textIn(fonts::c700_27, ui::MARGIN, 14, 34, Align::Left, b, Color::Black);
  static const char* const FLAG[] = {"Safety car", "Virtual safety car", "Red flag", "Yellow flag"};
  const RaceEvent* e = playback.over() ? nullptr : playback.event();
  if (e) {
    const char* flag = FLAG[static_cast<int>(e->flag)];
    g.fill(ui::MARGIN, 48, Gfx::textWidth(fonts::c500_28, flag) + 20, 34, Color::Black);
    g.textIn(fonts::c500_28, ui::MARGIN + 10, 48, 34, Align::Left, flag, Color::White);
  } else {
    const char* text = playback.over() ? "Finished" : playback.paused ? "Paused" : "Racing";
    g.textIn(fonts::c500_28, ui::MARGIN, 48, 34, Align::Left, text, Color::Black);
  }
  snprintf(b, sizeof b, " / %d", r.laps);
  const int w = g.text(fonts::x700_44, ui::right(g), 78, Align::Right, b, Color::Black);
  snprintf(b, sizeof b, "%d", std::min<int>(static_cast<int>(leader.progress) + 1, r.laps));
  g.text(fonts::x900_84, ui::right(g) - w, 78, Align::Right, b, Color::Black);
}

void ReplayActivity::drawTrack(Gfx& g, const Car* cars, int n, int top, int height) const {
  const Race& r = *playback.race();
  const Point16* o = outlineOf(r.entry.track);
  // Room around the outline for the name tags.
  const float s = std::min((g.width() - 28) / (TRACK_W + 60.0f), height / (TRACK_H + 72.0f));
  const float ox = (g.width() - TRACK_W * s) / 2, oy = top + (height - TRACK_H * s) / 2;
  static Point16 p[TRACK_POINTS];
  for (int i = 0; i < TRACK_POINTS; i++)
    p[i] = {static_cast<int16_t>(ox + o[i].x * s + 0.5f), static_cast<int16_t>(oy + o[i].y * s + 0.5f)};
  g.polyline(p, TRACK_POINTS, true, 22, Color::Black);  // a hollow road
  g.polyline(p, TRACK_POINTS, true, 17, Color::White);

  const float dx = p[3].x - p[0].x, dy = p[3].y - p[0].y, len = std::max(hypotf(dx, dy), 1.0f);
  const int nx = static_cast<int>(-dy / len * 19), ny = static_cast<int>(dx / len * 19);
  g.line(p[0].x + nx, p[0].y + ny, p[0].x - nx, p[0].y - ny, 5, Color::Black);  // the start line

  const auto place = [&](const Car& c) {
    const float at = (c.progress - floorf(c.progress)) * TRACK_POINTS;
    const int i = static_cast<int>(at) % TRACK_POINTS, k = (i + 1) % TRACK_POINTS;
    const float f = at - floorf(at);
    return Point16{static_cast<int16_t>(p[i].x + (p[k].x - p[i].x) * f),
                   static_cast<int16_t>(p[i].y + (p[k].y - p[i].y) * f)};
  };
  for (int k = n - 1; k >= 0; k--) {  // the leader last, on top
    if (cars[k].out) continue;
    const Point16 at = place(cars[k]);
    const bool picked = cars[k].driver == playback.followed;
    g.disc(at.x, at.y, k == 0 || picked ? 12 : 8, Color::Black);
    if (picked && k) g.disc(at.x, at.y, 9, Color::White);
  }
  // Name tags: the leader's above, the picked driver's below.
  constexpr int W = 62, H = 32;
  for (int k = n - 1; k >= 0; k--) {
    if (k && (cars[k].driver != playback.followed || cars[k].out)) continue;
    const Point16 at = place(cars[k]);
    const int x = std::clamp(at.x - W / 2, 16, g.width() - 16 - W);
    const int y = std::clamp(at.y + (k ? 24 : -56), top + 2, top + height - H - 2);
    g.line(at.x, at.y + (k ? 11 : -11), x + W / 2, y + H / 2, 3, Color::Black);
    g.fill(x, y, W, H, k ? Color::White : Color::Black);
    g.rect(x, y, W, H, 3, Color::Black);
    g.textIn(fonts::c700_27, x + W / 2, y, H, Align::Center, r.driver[cars[k].driver].code,
             k ? Color::Black : Color::White);
  }
}

// The first ten, or nine and the picked driver. The leader black, the picked driver framed.
void ReplayActivity::drawTower(Gfx& g, const Car* cars, int n, int top) const {
  const Race& r = *playback.race();
  const Car& leader = cars[0];
  const int column = ui::innerWidth(g) / 2, w = column - 20;
  int last = 9;
  for (int k = 10; k < n; k++)
    if (cars[k].driver == playback.followed) last = k;
  for (int i = 0; i < 10 && i < n; i++) {
    const int k = i == 9 ? last : i;
    const Car& c = cars[k];
    const Driver& d = r.driver[c.driver];
    const int x = ui::MARGIN + i / 5 * column, y = top + i % 5 * TOWER_ROW;
    const Color fg = k ? Color::Black : Color::White;
    if (!k) {
      g.fill(x, y, w, TOWER_ROW, Color::Black);
    } else if (c.driver == playback.followed) {
      g.rect(x, y, w, TOWER_ROW, 4, Color::Black);
    }
    char b[16];
    snprintf(b, sizeof b, "%d", k + 1);
    g.textIn(fonts::c500_29, x + 6, y, TOWER_ROW, Align::Left, b, fg);
    g.textIn(fonts::c700_29, x + 38, y, TOWER_ROW, Align::Left, d.code, fg);
    if (r.tyresKnown) {
      const char tyre[] = {Playback::tyreOn(d.stints, static_cast<int>(c.progress) + 1), '\0'};
      g.textIn(fonts::c500_29, x + 96, y, TOWER_ROW, Align::Left, tyre, fg);
    }
    const float behind = leader.progress - c.progress;
    if (c.out) {
      snprintf(b, sizeof b, "out");
    } else if (!k) {
      snprintf(b, sizeof b, playback.over() ? "won" : "leads");
    } else if (playback.over() && c.finished && d.laps == r.driver[leader.driver].laps) {
      snprintf(b, sizeof b, "+%.1f", static_cast<double>(c.end - leader.end) / 1000);
    } else if (behind >= 1) {
      snprintf(b, sizeof b, "+%d lap%s", static_cast<int>(behind), behind >= 2 ? "s" : "");
    } else {
      const uint32_t there = playback.when(leader.driver, c.progress);
      snprintf(b, sizeof b, "+%.1f",
               playback.time() > there ? static_cast<double>(playback.time() - there) / 1000 : 0.0);
    }
    g.textIn(fonts::c500_29, x + w - 6, y, TOWER_ROW, Align::Right, b, fg);
  }
}
