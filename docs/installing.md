# Installing

The short version is in the [README](../README.md#install). This page explains what happens and what to do if it
doesn't work. The commands are for Windows; on macOS and Linux write `python3` instead of `py`.

## What the script does

`install.py` (in the repository: `scripts/install.py`) runs [esptool](https://github.com/espressif/esptool) for you:

1. It checks that the device has the X3's chip, its 16 MB of flash and its two places for firmware, and that it isn't
   locked. If anything is different it stops and changes nothing.
2. It shows what is on the device and where PaperPitboard will go, and asks you.
3. It saves a copy of the whole flash as `x3-backup-<date>.bin`. Keep this file. **Don't share it**: it holds your
   Wi-Fi passwords.
4. It writes PaperPitboard into place 2, reads it back and compares.
5. It notes that this place starts from now on.

PaperPitboard always goes into **place 2**; whatever is in place 1 stays, with its settings. If the firmware you use
now is in place 2, it is replaced. The script says so before it asks, and the backup still has it.

To see what is where without changing anything: `py install.py info`. If you want to keep what is in place 2, add
`--place 1`; then the firmware in place 1 is replaced instead.

## Updating

Run the same command with the newer file. PaperPitboard is replaced where it is; settings and Wi-Fi networks stay.
If you still have your first backup, `--no-backup` skips making another.

## Finding the port

The script finds it. With several devices connected, name it:

- Windows: `--port COM3` (Device Manager → Ports)
- Linux: `--port /dev/ttyACM0`. You may have to join the group `dialout`: `sudo usermod -aG dialout $USER`, then log in
  again.
- macOS: `--port /dev/cu.usbmodem…` (`ls /dev/cu.*`)

## Python or esptool can't be installed or found

- Windows says "Python was not found": write `py`, not `python`. If `py` isn't found either, install Python from
  [python.org](https://www.python.org/downloads/) and open a new terminal.
- "externally-managed-environment" (macOS, Linux): give esptool a folder of its own, and use that folder's Python:

  ```sh
  python3 -m venv venv
  venv/bin/python -m pip install esptool
  venv/bin/python install.py paperpitboard-<version>-x3.bin
  ```

## It doesn't find the device

- Is it awake? The USB port is off while it sleeps. Press the power key; set "Sleep after" to "Never" if it keeps
  falling asleep.
- Try another cable. Many only charge.
- Close other programs that use the port, such as a serial monitor.
- If no computer ever sees it, its port may be locked. Then leave it as it is: PaperPitboard is not for locked devices.

## Without the script

If you know what you are doing: read the partition table, write the `.bin` to the `ota_0` or `ota_1` partition that
doesn't start, and set the start entry with ESP-IDF's `otatool.py switch_ota_partition`. Never write it to `0x0`, and
never use `erase-flash`.
