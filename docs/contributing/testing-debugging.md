# Testing and debugging

## Tests

```sh
python test/run.py              # everything
python test/run.py Replay       # only tests with "Replay" in their name
```

Nearly all code runs in the tests; only `lib/hal`, `main.cpp` and the Wi-Fi code need the device. `FakeDevice` stands
in for them: it has a clock, a battery, keys and an internet that the test controls. All data in the tests is made up.

`picture("name")` in a test compares the screen with `test/images/name.png`. If one differs, look at
`build/test/diff`. If the new one is right:

```sh
python test/run.py --accept
```

Then commit the pictures with your change.

## The log

Development builds write a log to the USB port:

```sh
pio device monitor
```

`LOG_INF("NET", "...")` adds a line (`lib/Log/Log.h`). Never log passwords. In release builds the log is empty.

They also take keys from there, which is handy for trying things: type `b`, `c`, `l`, `r`, `u`, `d` for Back, Confirm,
Left, Right, Up and Down, `s` to sleep and `h` for the free memory.

## Crashes

After a crash the next start shows what happened, on which screen, and two addresses. With the `firmware.elf` of the
same build they lead to the lines:

```sh
riscv32-esp-elf-addr2line -pfiaC -e .pio/build/default/firmware.elf 42012345 42054321
```

(The tool is in `~/.platformio/packages/toolchain-riscv32-esp/bin`.) Releases have the `.elf` attached.
