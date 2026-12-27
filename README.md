# PaperPitboard

Formula 1 on an e-paper pocket reader. Free, open source firmware for the **Xteink X3**: a countdown to the
next race, the calendar, the standings, and a replay of nearly every race since 2000.

<p>
  <img src="docs/images/home.png" width="200" alt="Countdown to the next race">
  <img src="docs/images/weekend_sprint.png" width="200" alt="Session times of a race weekend">
  <img src="docs/images/replay_paused.png" width="200" alt="A race replay">
  <img src="docs/images/lap_chart.png" width="200" alt="Lap chart">
</p>

*Drivers, teams and results in these pictures are made up.*

> PaperPitboard is an unofficial, non-commercial fan project and is not associated in any way with the Formula 1
> companies, the FIA, the teams or Xteink. F1, FORMULA ONE, FORMULA 1, FIA FORMULA ONE WORLD CHAMPIONSHIP, GRAND PRIX
> and related marks are trade marks of Formula One Licensing B.V.

## What it does

- **Next race**: circuit, date and countdown, also on the sleep screen.
- **Race weekend**: every session in your own time zone, with last year's winner.
- **Calendar and standings**: updated over Wi-Fi. A new season loads by itself.
- **Replay, 2000 to today**: the cars go round the circuit while the order, gaps, tyres, safety cars and flags change
  as they did in the race. With tyre and lap charts.
- **Wi-Fi setup with your phone** (scan a QR code) or on the device. Up to 8 networks.
- **Made for the battery**: Wi-Fi is on only while it loads something, and the device goes to sleep by itself.

What is available for which season:

| Seasons | Order and gaps | Pit stops | Tyres | Safety cars and flags |
|---|---|---|---|---|
| 2023 on | yes | yes | yes | yes |
| 2021 and 2022 | yes | yes | no | yes |
| 2011 to 2020 | yes | yes | no | no |
| 2000 to 2010 | yes | no | no | no |

## Install

You need an Xteink X3, a USB-C data cable, and a computer with [Python](https://www.python.org/downloads/).

> **Locked devices:** some X3 from third-party shops have their USB port locked. **Do not install PaperPitboard on
> one of those**, not even after unlocking it: it can't update itself over Wi-Fi, so if the port locks again there is
> no way back. X3 bought from xteink.com are not locked.

1. Download `paperpitboard-<version>-x3.bin` and `install.py` from the
   [releases page](https://github.com/sammekh/PaperPitboard/releases) into one folder.
2. Switch the X3 on and plug it in.
3. Open a terminal in that folder and run:

   ```sh
   py -m pip install esptool
   py install.py paperpitboard-<version>-x3.bin
   ```

   On macOS and Linux write `python3` instead of `py`.

The X3 has two places for firmware. The script first saves a copy of your whole device, then installs PaperPitboard
into the place that isn't in use, so the firmware you have now stays. [docs/installing.md](docs/installing.md) has the
details, and [docs/restoring.md](docs/restoring.md) explains how to go back.

You install it at your own risk: there is no warranty, and Xteink doesn't support other firmware.

Then see the [user guide](USER_GUIDE.md).

## Where the data comes from

- [OpenF1](https://openf1.org): calendar, and races from 2023 on (CC BY-NC-SA 4.0)
- [Jolpica-F1](https://github.com/jolpica/jolpica-f1): standings, and races before 2023 (CC BY-NC-SA 4.0)
- [FastF1](https://github.com/theOehrly/Fast-F1): was used to prepare the flags of 2021 and 2022
- [f1-circuits](https://github.com/bacinger/f1-circuits): the shape of the circuits (MIT)

OpenF1 and Jolpica-F1 don't allow commercial use, so **don't sell this firmware or devices with it installed**.

## Privacy

PaperPitboard has no server, no accounts and no tracking. The device asks OpenF1, Jolpica-F1 and the time server
`pool.ntp.org` directly; like every website you open, they see your internet address. Wi-Fi passwords are stored on the
device, not encrypted, so a backup of the device has them too: don't share it.

## Contributing

Bug reports and pull requests are welcome: start with [docs/contributing](docs/contributing/README.md).

```sh
git clone --recursive https://github.com/sammekh/PaperPitboard.git
py test/run.py      # the tests, no device needed (macOS, Linux: python3)
pio run             # builds the firmware
```

## Thanks

To the [FreeInk SDK](https://github.com/Free-Ink/freeink-sdk), which drives the hardware, and to OpenF1, Jolpica-F1 and
FastF1 for the data.

## Licence

PaperPitboard's own code is under the [MIT licence](LICENSE). That doesn't cover the race data and the parts made
by others: see [licenses](licenses/README.md).
