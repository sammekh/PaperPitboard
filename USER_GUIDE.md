# User guide

## Keys

Below the screen are four keys; the bar at the bottom of each screen says what they do there. The two side keys go up
and down. The power key puts the device to sleep and wakes it up.

## First start

PaperPitboard has a calendar built in, so it works at once. To set the clock and get new data, connect it to Wi-Fi:

1. On the home screen press the side key **Up** for the settings.
2. Go to **Network** with the right key and choose **Set up with a phone**.
3. Scan the code on the screen with your phone's camera and join the network it offers.
4. A page opens. Pick your Wi-Fi network, type the password, and send it.

Your phone also tells the device your time zone. You can change it under **General**.

No phone at hand? **Wi-Fi networks → Add** lists the networks around you, and you can type the password with the keys.
The X3 only knows 2.4 GHz Wi-Fi.

## Screens

**Home** shows the next race, with the date, the time and the battery at the top. From here: Weekend, Calendar, Stats,
Replay, and the settings with the side key Up.

**Weekend** has the times of all sessions, in your time zone. Prev and Next go through the season.

**Calendar** shows all races; the four directions move, Open goes to a weekend.

**Stats** has the drivers' and the teams' standings. Before a season's first race they are last season's final ones.

**Replay** opens the latest season, or the one you looked at last. The box at the top is the season: press Season to
fold out the list back to 2000, and Select to load another one. The side key Down goes to its races, and Up from the
first row goes back to the box.

A race loads in 5 to 20 seconds, depending on its year. After several older races in a row the data service asks for a
pause; the device waits and goes on, which can take a minute. Races aren't kept, so watching one again loads it again.

- The leader is black on the track and in the list. The side keys pick another driver to follow, who gets a frame.
- The left and right keys jump a lap; Pause stops the race and offers the tyres (or pit stops) and the lap chart.
- The cars' places on the track are worked out from their lap times; the map isn't recorded GPS.

## Settings

| Setting | Choices |
|---|---|
| **General** | |
| Time zone | by region and city |
| Clock | 24 or 12 hours |
| About | version, sources, licences |
| **Display** | |
| Sleep screen | countdown on black, on white, or empty |
| Sleep after | 1 to 30 minutes without a key press, or never |
| Battery level | on, off |
| Full refresh | after 5, 10, 15 or 30 changes. More often: cleaner picture. Less often: fewer flashes |
| **Replay** | |
| Replay length | how long a normal race of 90 minutes takes to watch: about 18, 9, 5 or 3 minutes |
| Flags | on, off |
| **Network** | |
| Wi-Fi networks | the saved ones, up to 8; add and forget |
| Set up with a phone | as above |
| Sync now | gets the calendar, standings and time at once |

While it is awake the device syncs by itself: at start-up, if the last time is more than an hour ago, and then every
six hours.

## Two firmwares on one device

The X3 has room for two. To start the other one, hold **Back** (the left one of the four keys) and the side key **Up**
together while you switch the device on. Whether the other firmware can switch back depends on that firmware; from a
computer it always works: `py install.py switch` (macOS, Linux: `python3 install.py switch`).

## When something is wrong

See [docs/troubleshooting.md](docs/troubleshooting.md).
