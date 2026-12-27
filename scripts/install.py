"""Installs PaperPitboard on an Xteink X3 over the USB cable, and puts backups back.

    py -m pip install esptool
    py install.py paperpitboard-1.0.0-x3.bin    back up, install and start it
    py install.py backup                        only save a copy of the whole device
    py install.py restore x3-backup-....bin     put such a copy back
    py install.py switch                        start the other firmware on the device
    py install.py info                          show what is on the device, change nothing

On macOS and Linux write python3 instead of py.

The X3 has room for two firmwares. The first time, PaperPitboard goes into the place
that isn't in use, so the firmware you have now stays. After that it is updated where
it is. Nothing else is touched: not the start-up program, not the table of places, not
the settings.
"""

import argparse
import datetime
import importlib.metadata
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

FLASH_SIZE = 16 * 1024 * 1024
TABLE_AT, TABLE_SIZE = 0x8000, 0xC00
SECTOR = 0x1000
ESP32_C3 = 5  # in the header of an image
MARK = b"PaperPitboard/"
NAME = "PaperPitboard"
PYTHON = "py" if sys.platform == "win32" else "python3"


class Stop(Exception):
    """Something isn't as expected. Its text is for the person at the keyboard."""


# ---------------------------------------------------------------- what is where


def read_table(data):
    """The places in the flash: {name: (type, subtype, offset, size)}."""
    places = {}
    for at in range(0, len(data) - 31, 32):
        magic, kind, sub, offset, size, name = struct.unpack_from("<HBBII16s", data, at)
        if magic != 0x50AA:
            break
        places[name.rstrip(b"\0").decode("ascii", "replace")] = (kind, sub, offset, size)
    return places


def find_slots(places):
    """The two firmware places and the note of which one starts."""
    apps = sorted((p for p in places.values() if p[0] == 0 and p[1] in (0x10, 0x11)), key=lambda p: p[1])
    ota = [p for p in places.values() if p[0] == 1 and p[1] == 0]
    if len(apps) != 2 or len(ota) != 1 or ota[0][3] < 2 * SECTOR:
        raise Stop("This device isn't laid out like an X3 with two firmware places. Nothing was changed.")
    return [(a[2], a[3]) for a in apps], ota[0][2]


def _valid(entry):
    seq, crc = struct.unpack_from("<I", entry)[0], struct.unpack_from("<I", entry, 28)[0]
    return seq not in (0, 0xFFFFFFFF) and crc == zlib.crc32(entry[:4], 0xFFFFFFFF)


def starting_slot(ota):
    """Which place the device starts, 0 or 1."""
    seqs = [struct.unpack_from("<I", ota, at)[0] for at in (0, SECTOR) if _valid(ota[at : at + 32])]
    return (max(seqs) - 1) % 2 if seqs else 0


def start_from(ota, slot):
    """What to write to start the other place: (offset in the note, one sector).

    The entry in force stays as it is, so a cable pulled out halfway does no harm.
    """
    seqs = [struct.unpack_from("<I", ota, at)[0] if _valid(ota[at : at + 32]) else 0 for at in (0, SECTOR)]
    seq = max(seqs) + 1
    while (seq - 1) % 2 != slot:
        seq += 1
    number = struct.pack("<I", seq)
    entry = number + b"\xff" * 24 + struct.pack("<I", zlib.crc32(number, 0xFFFFFFFF))
    return (SECTOR if seqs[0] >= seqs[1] and seqs[0] else 0), entry + b"\xff" * (SECTOR - len(entry))


def name_of(head):
    """The name of the firmware whose first bytes these are, or None if there is none."""
    if len(head) < 0x70 or head[0] != 0xE9 or struct.unpack_from("<I", head, 0x20)[0] != 0xABCD5432:
        return None
    name = head[0x50:0x70].split(b"\0")[0].decode("ascii", "replace")
    # What many firmwares are called because their build tool never set a name.
    return "another firmware" if name in ("", "arduino-lib-builder") else name


def choose_slot(names, starts):
    """Where PaperPitboard goes, 0 or 1, so that the other firmware in use stays."""
    if names.count(NAME) == 1:
        return names.index(NAME)  # an update
    return 1 - starts if names[starts] else starts


def check_image(data, room=None):
    if len(data) < 0x1000 or data[0] != 0xE9 or struct.unpack_from("<H", data, 12)[0] != ESP32_C3:
        raise Stop("That file isn't a firmware for the X3.")
    if MARK not in data:
        raise Stop("That file isn't PaperPitboard.")
    if room is not None and len(data) > room:
        raise Stop("The firmware is too big for its place on this device.")


# ---------------------------------------------------------------- the device


def esptool_args(version, port, after, command, *args):
    """What to call esptool with. Before version 5 its names had _ instead of -."""
    if int(version.split(".")[0]) < 5:
        after, command = after.replace("-", "_"), command.replace("-", "_")
        args = ["--" + a[2:].replace("-", "_") if a.startswith("--") else a for a in args]
    return ["--chip", "esp32c3", "-b", "921600", "--after", after, *(["--port", port] if port else []), command, *args]


class Device:
    def __init__(self, port):
        self.port = port

    def run(self, *args, show=False, after="no-reset"):
        try:
            version = importlib.metadata.version("esptool")
        except importlib.metadata.PackageNotFoundError:
            raise Stop(f"esptool is missing. Install it with: {PYTHON} -m pip install esptool") from None
        cmd = [sys.executable, "-m", "esptool", *esptool_args(version, self.port, after, *args)]
        done = subprocess.run(cmd, capture_output=not show, text=True)
        if done.returncode:
            text = "" if show else (done.stdout + done.stderr).strip()
            raise Stop(f"{text}\n\nThe device didn't answer. Is it switched on (not asleep) and is the cable a data cable?")
        return "" if show else done.stdout

    def read(self, offset, size, show=False):
        with tempfile.TemporaryDirectory() as folder:
            to = Path(folder) / "part.bin"
            self.run("read-flash", hex(offset), hex(size), str(to), show=show)
            data = to.read_bytes()
        if len(data) != size:
            raise Stop("Reading the device stopped too early. Try again.")
        return data

    def write(self, offset, file, show=False):
        self.run("write-flash", "--flash-size", "keep", hex(offset), str(file), show=show)
        self.run("verify-flash", hex(offset), str(file))

    def look(self):
        """Checks that this is an X3 whose flash may be written. Returns its places."""
        text = self.run("flash-id")
        if "16MB" not in text:
            raise Stop("This device doesn't have the X3's 16 MB of flash. Nothing was changed.")
        safe = self.run("get-security-info").lower()
        if "secure boot: enabled" in safe or "flash encryption: enabled" in safe:
            raise Stop("This device is locked to its own firmware. Nothing was changed.")
        self.slots, self.ota_at = find_slots(read_table(self.read(TABLE_AT, TABLE_SIZE)))
        self.ota = self.read(self.ota_at, 2 * SECTOR)
        self.starts = starting_slot(self.ota)
        self.names = [name_of(self.read(offset, 0x100)) for offset, _ in self.slots]

    def show(self):
        for i, name in enumerate(self.names):
            print(f"  Place {i + 1}: {name or 'empty'}{'  <- starts now' if i == self.starts else ''}")

    def start(self, slot):
        if slot != self.starts:
            offset, sector = start_from(self.ota, slot)
            with tempfile.TemporaryDirectory() as folder:
                file = Path(folder) / "start.bin"
                file.write_bytes(sector)
                self.write(self.ota_at + offset, file)
        self.restart()

    def restart(self):
        self.run("read-mac", after="hard-reset")


def ask(question, yes):
    if yes:
        return
    try:
        answer = input(f"{question} [y/N] ")
    except EOFError:
        answer = ""
    if answer.strip().lower() not in ("y", "yes"):
        raise Stop("Stopped. Nothing was changed.")


def backup(device, folder):
    to = folder / f"x3-backup-{datetime.datetime.now():%Y-%m-%d-%H%M%S}.bin"
    print("Saving a copy of the whole device. This takes about four minutes.")
    data = device.read(0, FLASH_SIZE, show=True)
    if not read_table(data[TABLE_AT : TABLE_AT + TABLE_SIZE]):
        raise Stop("The copy doesn't look right. Nothing was changed. Try again.")
    to.write_bytes(data)
    print(f"Saved: {to.resolve()}\nKeep it, but don't share it: it holds your Wi-Fi passwords.")


# ---------------------------------------------------------------- commands


def install(device, args):
    file = Path(args.what)
    if not file.is_file():
        raise Stop(f"There is no file {file}")
    image = file.read_bytes()
    check_image(image)
    device.look()
    print("On the device now:")
    device.show()
    slot = args.place - 1 if args.place else choose_slot(device.names, device.starts)
    offset, room = device.slots[slot]
    check_image(image, room)
    old, other = device.names[slot], device.names[1 - slot]
    print(f"\nPaperPitboard goes into place {slot + 1}" + (f" and replaces {old} there." if old else "."))
    if old and old != NAME and slot == device.starts:
        print("That is the firmware running now! Only the backup will still have it.")
    if other:
        print(f"What is in place {2 - slot} stays: {other}.")
    else:
        print(f"Place {2 - slot} is empty, so there will be no other firmware to switch to.")
    ask("Go on?", args.yes)
    if not args.no_backup:
        backup(device, Path(args.folder))
    print("Installing...")
    device.write(offset, file, show=True)
    device.start(slot)
    print("Done. The device is starting PaperPitboard. If nothing happens, press the power key.")


def restore(device, args):
    if not args.file:
        raise Stop(f"Which backup? {PYTHON} install.py restore x3-backup-....bin")
    file = Path(args.file)
    if not file.is_file():
        raise Stop(f"There is no file {file}")
    data = file.read_bytes()
    if len(data) != FLASH_SIZE or data[0] != 0xE9 or not read_table(data[TABLE_AT : TABLE_AT + TABLE_SIZE]):
        raise Stop("That file isn't a complete backup of an X3.")
    if "16MB" not in device.run("flash-id"):
        raise Stop("This device doesn't have the X3's 16 MB of flash. Nothing was changed.")
    print("Everything on the device is replaced by the backup, settings included.")
    print("Use a backup of this very device. Leave the cable in until it is done.")
    ask("Go on?", args.yes)
    device.write(0, file, show=True)
    device.restart()
    print("Done. The device is as it was when the backup was made.")


def switch(device, args):
    device.look()
    to = 1 - device.starts
    device.show()
    if device.names[to] is None:
        raise Stop("There is no other firmware on this device.")
    ask(f"Start {device.names[to]} from now on?", args.yes)
    device.start(to)
    print("Done.")


def info(device, args):  # noqa: ARG001
    device.look()
    device.show()
    device.restart()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("what", help="a firmware file, or: backup, restore, switch, info")
    p.add_argument("file", nargs="?", help="the backup, for restore")
    p.add_argument("--port", help="the USB port, such as COM3 or /dev/ttyACM0 (found by itself if left out)")
    p.add_argument("--place", type=int, choices=(1, 2), help="which firmware place to write (chosen by itself if left out)")
    p.add_argument("--folder", default=".", help="where backups are saved")
    p.add_argument("--no-backup", action="store_true", help="skip the backup: only if you have one already")
    p.add_argument("--yes", action="store_true", help="don't ask")
    args = p.parse_args()
    device = Device(args.port)
    commands = {
        "backup": lambda: (backup(device, Path(args.folder)), device.restart()),
        "restore": lambda: restore(device, args),
        "switch": lambda: switch(device, args),
        "info": lambda: info(device, args),
    }
    try:
        commands.get(args.what, lambda: install(device, args))()
    except Stop as e:
        print(e, file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        print("\nStopped.", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
