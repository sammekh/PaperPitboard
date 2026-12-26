#include "Problem.h"

const ProblemText& textOf(Problem p) {
  static const ProblemText TEXT[] = {
      {"", ""},
      {"No Wi-Fi set up yet.", "Open Settings, Network, and set up Wi-Fi."},
      {"No saved Wi-Fi network is in range.", "Move closer to your router, or add the network that is here."},
      {"The Wi-Fi password is wrong.", "Enter it again: Settings, Network."},
      {"Couldn't join the Wi-Fi network.", "Try again. If it stays like this, restart your router."},
      {"Wi-Fi works, but there is no internet.", "Check your router's internet connection."},
      {"The clock couldn't be set.", "Your network may block time servers (NTP)."},
      {"The data service is busy.", "It allows only so many requests. Try again in a few minutes."},
      {"The data service is closed right now.",
       "OpenF1 pauses free access while a session runs. Try again about 30 "
       "minutes after it ends."},
      {"The data service isn't answering.", "It may be down. Try again later."},
      {"The data service doesn't have this.", "For a race that just ended, try again in an hour."},
      {"The answer arrived damaged.", "The connection may be weak. Try again."},
      {"Not enough memory.", "Switch the device off and on, then try again."},
      {"The next calendar isn't published yet.", "It appears here by itself once it is."},
      {"No races run yet this season.", "The first one appears about an hour after it ends."},
      {"There are no lap times for this race.", "Pick another race."},
      {"Stopped.", ""},
  };
  static_assert(sizeof TEXT / sizeof TEXT[0] == static_cast<int>(Problem::Cancelled) + 1);
  return TEXT[static_cast<int>(p)];
}
