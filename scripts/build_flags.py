"""Build lib/F1Data/Flags.cpp: the real safety cars and flags of the 2021 and 2022
races, which Jolpica-F1 (the source of those races) doesn't have.

    python scripts/build_flags.py

From FastF1's mirror of F1's timing archive, which has only these two years
(TrackStatus, SessionStatus, LapCount: small files). Times are counted from
the start of the race, as Jolpica's lap times are. Where Jolpica's laps leave
out part of a red flag (Japan 2022: exactly two hours), so do these.

"""
import json
import statistics
import urllib.parse
from collections import defaultdict

from common import fetch, jolpica, ms, write

MIRROR = "https://livetiming-mirror.fastf1.dev/static/"
START = 250  # the session's "Started" comes this long before Jolpica's time 0 (seen in 7 races)
SC, VSC, RED, YELLOW = range(4)
KIND_NAMES = ["Flag::SafetyCar", "Flag::Virtual", "Flag::Red", "Flag::Yellow"]
KIND = {"2": YELLOW, "4": SC, "5": RED, "6": VSC, "7": VSC}


def mirror(path):
    name = "m_" + "".join(c if c.isalnum() and c.isascii() else "_" for c in path)
    return fetch(MIRROR + urllib.parse.quote(path), name, 1).decode("utf-8-sig")


def stream(path, name):
    """[(ms, value)] of a .jsonStream file."""
    out = []
    for line in mirror(path + name + ".jsonStream").splitlines():
        if line.strip():
            h, m, s = line[:12].split(":")
            out.append((round((int(h) * 3600 + int(m) * 60 + float(s)) * 1000), json.loads(line[12:])))
    return out


def lead_times(year, rnd):
    """Jolpica: when the leader finished each lap."""
    cum, total, off = defaultdict(int), 1, 0
    lead = {}
    while off < total:
        d = jolpica(f"{year}/{rnd}/laps.json?limit=100&offset={off}")
        total, off = int(d["total"]), off + 100
        for lap in d["RaceTable"]["Races"][0]["Laps"]:
            n = int(lap["number"])
            for t in lap["Timings"]:
                cum[t["driverId"]] += ms(t["time"])
                lead[n] = min(lead.get(n, 1 << 40), cum[t["driverId"]])
    return lead


def race_events(year, rnd, path):
    status = [(t, v["Status"]) for t, v in stream(path, "SessionStatus")]
    t0 = next(t for t, s in status if s == "Started") + START
    end = next((t for t, s in status if s == "Finished"), None) or next(t for t, s in status if s == "Finalised")
    stops, open_ = [], None
    for t, s in status:
        if s == "Aborted":
            open_ = t
        elif open_ and s in ("Started", "Finished", "Finalised"):
            stops.append((open_, t))
            open_ = None
    # What Jolpica's lap times leave out of each stop.
    missing = [0] * len(stops)
    if stops:
        lead = lead_times(year, rnd)
        off = [(t, t - lead[v["CurrentLap"] - 1]) for t, v in stream(path, "LapCount") if v.get("CurrentLap", 1) - 1 in lead]
        prev = t0
        for i, (a, b) in enumerate(stops):
            nxt = stops[i + 1][0] if i + 1 < len(stops) else 1 << 40
            after = [o for t, o in off if b < t <= nxt]
            if after:
                now = statistics.median(after)
                missing[i] = round(now - prev) if abs(now - prev) > 5000 else 0
                prev += missing[i]

    def rel(t):
        r = t - t0
        for (a, b), m in zip(stops, missing):
            if t >= b:
                r -= m
            elif t > a:
                r = min(r, b - t0 - m)
        return max(r, 0)

    # The track status, with the stops cut out of it.
    ev, cur, since = [], None, 0
    for t, v in stream(path, "TrackStatus") + [(end, {"Status": "1"})]:
        t = min(t, end)
        k = KIND.get(v.get("Status"))
        if k == cur:
            continue
        if cur is not None and cur != RED and t > since:
            ev.append((since, t, cur))
        cur, since = k, t
    parts = []
    for a, b, k in ev:
        for x, y in stops:
            if a < y and b > x:
                if a < x:
                    parts.append((a, x, k))
                a = max(a, y)
        if b > a:
            parts.append((a, b, k))
    parts += [(x, y, RED) for x, y in stops]
    out = [(rel(a), rel(b), k) for a, b, k in sorted(parts) if b > t0]
    return [e for e in out if e[1] - e[0] >= (5000 if e[2] == YELLOW else 1)], missing


def main():
    events, index = [], []
    for year in (2021, 2022):
        rounds = {r["date"]: int(r["round"]) for r in jolpica(f"{year}.json?limit=40")["RaceTable"]["Races"]}
        for m in json.loads(mirror(f"{year}/Index.json"))["Meetings"]:
            for s in m["Sessions"]:
                if s.get("Name") != "Race" or not s.get("Path"):
                    continue
                rnd = rounds.pop(s["StartDate"][:10])
                ev, missing = race_events(year, rnd, s["Path"])
                index.append((year * 100 + rnd, len(events), len(ev)))
                events += ev
                n = [sum(e[2] == k for e in ev) for k in range(4)]
                print(f"{year} {rnd:2} {m['Name']:28} SC {n[0]} VSC {n[1]} red {n[2]} yellow {n[3]}" + (f"  left out {missing}" if any(missing) else ""))
        assert not rounds, rounds
    index.sort()
    write("Flags.cpp", ["// Generated by scripts/build_flags.py. Do not edit.", '#include "Flags.h"', "",
                        "static const RaceEvent EVENTS[] = {",
                        *[f"    {{{a}, {b}, {KIND_NAMES[k]}}}," for a, b, k in events], "};", "",
                        "static const struct {", "  int key;", "  uint16_t first, n;", "} RACES[] = {",
                        *[f"    {{{k}, {f}, {n}}}," for k, f, n in index], "};", "",
                        "const RaceEvent* flagsOf(int key, int& n) {", "  for (const auto& r : RACES)",
                        "    if (r.key == key) {", "      n = r.n;", "      return &EVENTS[r.first];", "    }", "  n = 0;",
                        "  return nullptr;", "}", ""])
    print(len(index), "races,", len(events), "events")


if __name__ == "__main__":
    main()
