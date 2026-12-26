# Licences

PaperPitboard's own code is under the MIT licence in the root [LICENSE](../LICENSE). What it is built with keeps its
own licence:

| What | Licence | Text |
|---|---|---|
| FreeInk SDK | MIT, some parts have their own | `freeink-sdk/LICENSE`, `freeink-sdk/NOTICE`; with a release `FreeInk-SDK-….txt` |
| Arduino core for ESP32 | LGPL-2.1-or-later | [LGPL-2.1.txt](LGPL-2.1.txt) |
| ESP-IDF, Mbed TLS | Apache-2.0 | [Apache-2.0.txt](Apache-2.0.txt) |
| FreeRTOS, lwIP, wpa_supplicant, http_parser, newlib, GCC runtime | MIT, BSD, GPL with runtime exception | [platform.txt](platform.txt) |
| Mozilla's root certificates, unchanged, as ESP-IDF includes them | MPL-2.0 | [text](https://www.mozilla.org/MPL/2.0/), [source](https://curl.se/docs/caextract.html) |
| QR Code generator by Project Nayuki | MIT | [QrCode-MIT.txt](QrCode-MIT.txt) |
| DNS server from ESP-IDF's examples | Unlicense or CC0-1.0 | `lib/DnsServer/dns_server.h` |
| Sofia Sans, also as converted to `lib/Fonts` | SIL Open Font License 1.1 | [SofiaSans-OFL.txt](SofiaSans-OFL.txt) |
| Circuit outlines in `lib/F1Data/Tracks.cpp`, from f1-circuits | MIT | [f1-circuits-MIT.txt](f1-circuits-MIT.txt) |
| Time zones in `lib/F1Data/TimeZones.cpp`, from the IANA database | public domain | [source](https://www.iana.org/time-zones) |

`scripts/build_licenses.py` puts `platform.txt` together from the packages the firmware is built with.

## Data

The MIT licence doesn't cover these. Because of them the firmware as a whole is for non-commercial use only.

- `lib/Season/BuiltIn.cpp` comes from OpenF1 and Jolpica-F1, both under
  [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/): name them, no commercial use, and pass it on
  under the same terms. The firmware loads the rest from them while it runs.
- `lib/F1Data/Flags.cpp` was prepared with FastF1 (MIT) from Formula 1's timing archive.

If you hold rights to something here and want it changed or removed, please open an issue.

## Rebuilding a release

The LGPL gives you the right to change the Arduino core and build the firmware with it. Everything needed is here: get
the release's tag with its submodule and follow [getting started](../docs/contributing/getting-started.md);
`platformio.ini` names the exact version of the platform.
