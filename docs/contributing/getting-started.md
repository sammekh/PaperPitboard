# Getting started

Where a command says `python`, write `py` on Windows and `python3` on macOS and Linux.

## Get the code

```sh
git clone --recursive https://github.com/sammekh/PaperPitboard.git
cd PaperPitboard
```

Without `--recursive`, run `git submodule update --init` afterwards.

## Run the tests

You need Python 3.10 or later and a C++20 compiler: `g++`, `clang++`, or `python -m pip install ziglang`, which also
works on Windows.

```sh
python test/run.py
```

## Build the firmware

Install the PlatformIO core of the pioarduino project in exactly this version. The build compiles parts of the
framework, and other versions of the core break that:

```sh
python -m pip install https://github.com/pioarduino/platformio-core/archive/refs/tags/v6.1.19.zip
pio pkg install
~/.platformio/penv/bin/python -m pip install pioarduino==6.1.19      # Windows: penv\Scripts\python.exe
pio run
```

The first build downloads about 3 GB and takes a while; later ones take a minute.

- On Windows use PowerShell or the command prompt. ESP-IDF doesn't build from Git Bash.
- If the build stops with an error about `git-data/head-ref`, the repository has no commit yet: make one.
- After changing `custom_sdkconfig` in `platformio.ini`, delete `.pio`, `.dummy`, `CMakeLists.txt` and `sdkconfig*`.

## Install your build

```sh
python -m pip install esptool
python scripts/install.py .pio/build/default/firmware.bin
```

This is the same script users have; it keeps the other firmware on the device. `pio run -t upload` is switched off on
purpose: it would write over that other firmware.
