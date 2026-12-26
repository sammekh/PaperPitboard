#include "Example.h"

#include <stdarg.h>
#include <time.h>

#include "Shim.h"

static std::string text(const char* format, ...) {
  char b[512];
  va_list args;
  va_start(args, format);
  vsnprintf(b, sizeof b, format, args);
  va_end(args);
  return b;
}

static std::string iso(int64_t ms) {  // like OpenF1's
  const time_t s = static_cast<time_t>(ms / 1000);
  tm t;
  gmtime_r(&s, &t);
  return text("%04d-%02d-%02d %02d:%02d:%02d.%03d000+00:00", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour,
              t.tm_min, t.tm_sec, static_cast<int>(ms % 1000));
}

static constexpr int64_t START = 1772982000000;  // 2026-03-08 15:00 UTC

std::string example::code(int car) {
  return {static_cast<char>('A' + car / 10), static_cast<char>('A' + car % 10), 'X'};
}
int example::number(int car) { return 10 + car * 3; }

static int lapTime(int car, int lap) {  // lap from 1; ms
  return 90000 + car * 150 + (lap * 37 + car * 11) % 400 + (lap == 1 ? 4000 : 0) + (lap == 10 + car % 5 ? 21000 : 0);
}
static int lapsOf(int car) { return car == 3 ? 12 : example::LAPS; }

void example::addOpenF1(FileSource& s) {
  const std::string k = std::to_string(SESSION);
  s.canned["sessions?year=2026&session_name=Race"] =
      std::string("circuit_key,circuit_short_name,date_end,date_start,is_cancelled,location,session_key\n") +
      "63,Sakhir,2026-03-08 17:00:00+00:00,2026-03-08 15:00:00+00:00,False,Sakhir," + k +
      "\n"
      "149,Jeddah,2026-03-15 19:00:00+00:00,2026-03-15 17:00:00+00:00,True,Jeddah,9002\n"
      "9999,\"New, Town\",2026-03-22 07:00:00+00:00,2026-03-22 05:00:00+00:00,False,\"New, Town\",9003\n"
      "22,Monte Carlo,2027-06-06 15:00:00+00:00,2027-06-06 13:00:00+00:00,False,Monaco,9004\n";

  std::string drivers = "broadcast_name,driver_number,last_name,name_acronym\n", laps, stints;
  for (int c = 0; c < CARS; c++)
    drivers += text("\"X, %s\",%d,Driver %s,%s\n", code(c).c_str(), number(c), code(c).c_str(), code(c).c_str());
  s.canned["drivers?session_key=" + k] = drivers;

  laps = "date_start,driver_number,is_pit_out_lap,lap_duration,lap_number,segments_sector_1\n";
  stints = "compound,driver_number,lap_end,lap_start,stint_number\n";
  for (int c = 0; c < CARS; c++) {
    int64_t t = START;
    for (int k = 1; k <= lapsOf(c); k++) {
      // The first lap never has a time in OpenF1's data; its end is the start of the second.
      const std::string time = k == 1 ? "" : text("%.3f", lapTime(c, k) / 1000.0);
      laps += text("%s,%d,False,%s,%d,\"[None, 2049]\"\n", iso(t).c_str(), number(c), time.c_str(), k);
      t += lapTime(c, k);
    }
    const int stop = 10 + c % 5;
    stints += text("MEDIUM,%d,%d,1,1\n", number(c), stop < lapsOf(c) ? stop : lapsOf(c));
    if (stop < lapsOf(c)) stints += text("HARD,%d,%d,%d,2\n", number(c), lapsOf(c), stop + 1);
  }
  s.canned["laps?session_key=" + k] = laps;
  s.canned["stints?session_key=" + k] = stints;

  std::string control = "category,date,flag,message,sector\n";
  const auto say = [&](int second, const char* flag, const char* message, const char* sector) {
    control += iso(START + second * 1000) + "," + flag + "," + message + "," + sector + "\n";
    control.insert(control.rfind('\n', control.size() - 2) + 1, "Flag,");
  };
  say(-600, "GREEN", "GREEN LIGHT - PIT EXIT OPEN", "");
  say(100, "YELLOW", "YELLOW IN TRACK SECTOR 4", "4");
  say(104, "DOUBLE YELLOW", "DOUBLE YELLOW IN TRACK SECTOR 5", "5");
  say(130, "CLEAR", "CLEAR IN TRACK SECTOR 4", "4");
  say(140, "CLEAR", "CLEAR IN TRACK SECTOR 5", "5");
  say(300, "YELLOW", "YELLOW IN TRACK SECTOR 7", "7");
  say(303, "CLEAR", "CLEAR IN TRACK SECTOR 7", "7");  // too short to show
  say(600, "", "SAFETY CAR DEPLOYED", "");
  say(900, "", "SAFETY CAR IN THIS LAP", "");
  say(1200, "", "VSC DEPLOYED", "");
  say(1260, "", "VSC ENDING", "");
  say(1500, "RED", "RED FLAG", "");
  say(2000, "GREEN", "GREEN LIGHT - PIT EXIT OPEN", "");
  s.canned["race_control?session_key=" + k] = control;
}

static std::string clockTime(int ms) { return text("%d:%02d.%03d", ms / 60000, ms / 1000 % 60, ms % 1000); }

void example::addJolpica(FileSource& s) {
  s.canned["2011.json?limit=40"] =
      R"({"MRData":{"total":"2","RaceTable":{"season":"2011","Races":[)"
      R"({"season":"2011","round":"1","raceName":"Bahrain Grand Prix","Circuit":{"circuitId":"bahrain","Location":{"locality":"Sakhir"}},"date":"2011-03-13","time":"12:00:00Z"},)"
      R"({"season":"2011","round":"2","raceName":"Old Town Grand Prix","Circuit":{"circuitId":"old_town","Location":{"locality":"Old Town"}},"date":"2011-03-27"}]}}})";

  std::string results = R"({"MRData":{"total":"20","RaceTable":{"Races":[{"round":"1","Results":[)";
  for (int c = 0; c < CARS; c++) {
    // Without a code, as many drivers before 2014: it comes from the last name.
    const std::string own = c % 2 ? text(R"("code":"%s",)", code(c).c_str()) : "";
    results += text(R"(%s{"position":"%d","Driver":{"driverId":"first_x%c%cson",%s"familyName":"X%c%cs\u00f6n"}})",
                    c ? "," : "", c + 1, 'a' + c / 10, 'a' + c % 10, own.c_str(), 'a' + c / 10, 'a' + c % 10);
  }
  s.canned["2011/1/results.json?limit=40"] = results + "]}]}}}";

  std::vector<std::pair<int, std::string>> times;  // lap, entry
  std::vector<std::string> stops;
  for (int k = 1; k <= LAPS; k++)
    for (int c = 0; c < CARS; c++) {
      if (k > lapsOf(c)) continue;
      const std::string id = text("first_x%c%cson", 'a' + c / 10, 'a' + c % 10);
      const int stopped = k == 20 ? 3000000 : 0;  // 50 minutes in the pits: the race was stopped
      times.push_back({k, text(R"({"driverId":"%s","position":"1","time":"%s"})", id.c_str(),
                               clockTime(lapTime(c, k) + stopped).c_str())});
      if (k == 10 + c % 5)
        stops.push_back(
            text(R"({"driverId":"%s","lap":"%d","stop":"1","time":"14:20:00","duration":"22.1"})", id.c_str(), k));
    }
  for (size_t from = 0; from < times.size(); from += 100) {
    std::string page =
        text(R"({"MRData":{"total":"%d","RaceTable":{"Races":[{"round":"1","Laps":[)", static_cast<int>(times.size()));
    int lap = 0;
    for (size_t i = from; i < from + 100 && i < times.size(); i++) {
      if (times[i].first != lap) {
        page += text(R"(%s{"number":"%d","Timings":[)", lap ? "]}," : "", times[i].first);
        lap = times[i].first;
      } else {
        page += ",";
      }
      page += times[i].second;
    }
    s.canned[text("2011/1/laps.json?limit=100&offset=%d", static_cast<int>(from))] = page + "]}]}]}}}";
  }
  std::string page = text(R"({"MRData":{"total":"%d","RaceTable":{"Races":[{"round":"1","PitStops":[)",
                          static_cast<int>(stops.size()));
  for (size_t i = 0; i < stops.size(); i++) page += (i ? "," : "") + stops[i];
  s.canned["2011/1/pitstops.json?limit=100&offset=0"] = page + "]}]}}}";
}

void example::addCalendar(FileSource& s, int year) {
  s.canned[text("meetings?year=%d", year)] =
      "circuit_key,gmt_offset,location,meeting_key,meeting_name\n"
      "63,03:00:00,Sakhir,100,Pre-Season Testing\n"
      "10,11:00:00,Melbourne,101,Australian Grand Prix\n"
      "151,-04:00:00,Miami Gardens,102,Miami Grand Prix\n"
      "9999,05:30:00,New Town,103,New Town Grand Prix\n"
      "70,04:00:00,Yas Marina,104,Abu Dhabi Grand Prix\n"
      "39,02:00:00,Monza,105,Called Off Grand Prix\n";
  std::string t = "date_start,is_cancelled,meeting_key,session_name\n";
  const auto add = [&](const char* at, int meeting, const char* name, const char* off = "False") {
    t += text("%d-%s:00+00:00,%s,%d,%s\n", year, at, off, meeting, name);
  };
  add("02-20 08:00", 100, "Day 1");
  add("12-06 13:00", 104, "Race");  // not in order
  add("03-05 01:30", 101, "Practice 1");
  add("03-05 05:00", 101, "Practice 2");
  add("03-06 01:30", 101, "Practice 3");
  add("03-06 05:00", 101, "Qualifying");
  add("03-07 04:00", 101, "Race");
  add("04-30 16:30", 102, "Practice 1");
  add("04-30 20:30", 102, "Sprint Qualifying");
  add("05-01 16:00", 102, "Sprint");
  add("05-01 20:00", 102, "Qualifying");
  add("05-02 20:00", 102, "Race");
  add("08-01 09:00", 103, "Race");
  add("09-05 13:00", 105, "Race", "True");
  s.canned[text("sessions?year=%d", year)] = t;
}

void example::addStandings(FileSource& s, int year, int round) {
  std::string d = text(
      R"({"MRData":{"total":"20","StandingsTable":{"season":"%d","round":"%d","StandingsLists":[{"season":"%d","round":"%d","DriverStandings":[)",
      year, round, year, round);
  std::string c = text(
      R"({"MRData":{"total":"11","StandingsTable":{"season":"%d","round":"%d","StandingsLists":[{"season":"%d","round":"%d","ConstructorStandings":[)",
      year, round, year, round);
  const auto points = [](int i) { return i ? text("%d", 240 - i * 12) : std::string("250.5"); };
  for (int i = 0; i < CARS; i++)
    d += text(
        R"(%s{"position":"%d","points":"%s","wins":"0","Driver":{"driverId":"x","familyName":"Driver %s"},"Constructors":[{"name":"Team"}]})",
        i ? "," : "", i + 1, points(i).c_str(), code(i).c_str());
  for (int i = 0; i < 11; i++)
    c += text(R"(%s{"position":"%d","points":"%s","wins":"0","Constructor":{"constructorId":"x","name":"%s"}})",
              i ? "," : "", i + 1, points(i).c_str(), i == 2 ? "Haas F1 Team" : text("Team %c", 'A' + i).c_str());
  s.canned[text("%d/driverstandings.json?limit=40", year)] = d + "]}]}}}";
  s.canned[text("%d/constructorstandings.json?limit=40", year)] = c + "]}]}}}";
}
