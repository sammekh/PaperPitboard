"""The decisions of scripts/install.py, without a device."""

import argparse
import contextlib
import io
import struct
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "scripts"))
import install  # noqa: E402


def place(kind, sub, offset, size, name):
    return struct.pack("<HBBII16sI", 0x50AA, kind, sub, offset, size, name.encode(), 0)


X3 = (
    place(1, 2, 0x9000, 0x5000, "nvs")
    + place(1, 0, 0xE000, 0x2000, "otadata")
    + place(0, 0x10, 0x10000, 0x770000, "app0")
    + place(0, 0x11, 0x780000, 0x770000, "app1")
).ljust(install.TABLE_SIZE, b"\xff")


def note(*seqs):
    """The note of which place starts. 0: no entry."""
    out = b""
    for seq in seqs:
        n = struct.pack("<I", seq)
        entry = n + b"\xff" * 24 + struct.pack("<I", zlib.crc32(n, 0xFFFFFFFF)) if seq else b""
        out += entry.ljust(install.SECTOR, b"\xff")
    return out


def image(name, size=0x2000):
    data = bytearray(size)
    data[0] = 0xE9
    struct.pack_into("<H", data, 12, install.ESP32_C3)
    struct.pack_into("<I", data, 0x20, 0xABCD5432)
    data[0x50 : 0x50 + len(name)] = name.encode()
    if name == "PaperPitboard":
        data[0x1000 : 0x1000 + len(install.MARK)] = install.MARK
    return bytes(data)


class FakeDevice(install.Device):
    """A device in memory that notes every write."""

    def __init__(self, first, second, ota):
        super().__init__(None)
        self.flash = bytearray(b"\xff" * install.FLASH_SIZE)
        self.flash[0] = 0xE9
        self.put(install.TABLE_AT, X3)
        self.put(0xE000, ota)
        for at, what in ((0x10000, first), (0x780000, second)):
            if what:
                self.put(at, image(what))
        self.writes = []

    def put(self, at, data):
        self.flash[at : at + len(data)] = data

    def run(self, *args, **_):
        if args[0] == "flash-id":
            return "Detected flash size: 16MB"
        if args[0] == "read-flash":
            at, size = int(args[1], 16), int(args[2], 16)
            Path(args[3]).write_bytes(self.flash[at : at + size])
        if args[0] == "write-flash":
            data = Path(args[-1]).read_bytes()
            self.writes.append((int(args[-2], 16), len(data)))
            self.put(int(args[-2], 16), data)
        return ""


class Install(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.file = self.folder / "new.bin"
        self.file.write_bytes(image("PaperPitboard", 0x3000))

    def install(self, device, place=None, no_backup=True):
        install.install(
            device,
            argparse.Namespace(what=str(self.file), place=place, no_backup=no_backup, yes=True, folder=self.folder),
        )
        device.look()

    def test_keeps_the_firmware_in_use(self):
        ours = "PaperPitboard"
        for first, second, ota, goes_to in (
            ("reader", None, note(0, 0), 1),  # new on the device: the place that isn't in use
            ("reader", "other", note(1, 0), 1),
            ("reader", "other", note(3, 2), 1),
            ("reader", "other", note(1, 2), 0),
            (None, "reader", note(1, 2), 0),
            (None, "reader", note(0, 0), 0),  # the empty place is noted, so the device starts the other one
            (ours, "reader", note(1, 0), 0),  # an update: where it is, in use or not
            (ours, "reader", note(1, 2), 0),
            ("reader", ours, note(1, 0), 1),
            ("reader", ours, note(1, 2), 1),
            (ours, ours, note(1, 0), 1),  # twice
            (ours, ours, note(1, 2), 0),
        ):
            with self.subTest(first=first, second=second, goes_to=goes_to):
                d = FakeDevice(first, second, ota)
                started = install.starting_slot(ota)
                self.install(d)
                self.assertEqual(d.starts, goes_to)
                self.assertEqual(d.names[goes_to], ours)
                self.assertEqual(d.names[1 - goes_to], (first, second)[1 - goes_to])
                # The app and, if the other place started before, one sector of the note. Nothing else.
                self.assertEqual(d.writes[0], ((0x10000, 0x780000)[goes_to], 0x3000))
                self.assertEqual(len(d.writes), 1 if started == goes_to else 2)
                if started != goes_to:
                    self.assertIn(d.writes[1], ((0xE000, 0x1000), (0xF000, 0x1000)))

    def test_updates_stay_in_their_place(self):
        d = FakeDevice("reader", "other", note(1, 2))
        for _ in range(3):
            self.install(d)
            self.assertEqual(d.names, ["PaperPitboard", "other"])
            self.assertEqual(d.starts, 0)

    def test_warns_before_the_running_firmware_goes(self):
        for second, place, warns in (("reader", 2, True), ("reader", 1, False), ("reader", None, False),
                                     ("PaperPitboard", 2, False), ("PaperPitboard", None, False)):
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                self.install(FakeDevice("other", second, note(1, 2)), place=place)
            self.assertEqual("running now!" in out.getvalue(), warns)

    def test_another_place_only_when_asked(self):
        d = FakeDevice("reader", "other", note(1, 2))
        self.install(d, place=2)
        self.assertEqual(d.names, ["reader", "PaperPitboard"])
        self.assertEqual(d.starts, 1)

    def test_backup_and_restore(self):
        d = FakeDevice("reader", None, note(1, 0))
        before = bytes(d.flash)
        self.install(d, no_backup=False)
        self.assertNotEqual(bytes(d.flash), before)
        saved = next(self.folder.glob("x3-backup-*.bin"))
        install.restore(d, argparse.Namespace(file=str(saved), yes=True))
        self.assertEqual(bytes(d.flash), before)

    def test_switches_there_and_back(self):
        d = FakeDevice("reader", "PaperPitboard", note(1, 2))
        for expected in (0, 1, 0):
            install.switch(d, argparse.Namespace(yes=True))
            d.look()
            self.assertEqual(d.starts, expected)

    def test_the_entry_in_force_is_never_overwritten(self):
        for seqs in ((1, 0), (1, 2), (3, 2), (0, 2), (7, 8)):
            ota = note(*seqs)
            now = install.starting_slot(ota)
            at, sector = install.start_from(ota, 1 - now)
            self.assertEqual(at, 0 if seqs[1] > seqs[0] else install.SECTOR)
            new = bytearray(ota)
            new[at : at + install.SECTOR] = sector
            self.assertEqual(install.starting_slot(bytes(new)), 1 - now)

    def test_a_damaged_entry_does_not_count(self):
        ota = bytearray(note(1, 2))
        ota[install.SECTOR + 28] ^= 1
        self.assertEqual(install.starting_slot(bytes(ota)), 0)

    def test_speaks_to_old_and_new_esptool(self):
        write = ("COM_3", "no-reset", "write-flash", "--flash-size", "keep", "0x780000", "my_new-file.bin")
        start = ["--chip", "esp32c3", "-b", "921600", "--after"]
        end = ["keep", "0x780000", "my_new-file.bin"]
        new = [*start, "no-reset", "--port", "COM_3", "write-flash", "--flash-size", *end]
        old = [*start, "no_reset", "--port", "COM_3", "write_flash", "--flash_size", *end]
        self.assertEqual(install.esptool_args("5.7.0", *write), new)
        self.assertEqual(install.esptool_args("4.14.0", *write), old)
        self.assertNotIn("--port", install.esptool_args("5.7.0", None, "no-reset", "flash-id"))

    def test_names(self):
        self.assertEqual(install.name_of(image("reader")), "reader")
        self.assertEqual(install.name_of(image("arduino-lib-builder")), "another firmware")
        self.assertIsNone(install.name_of(b"\xff" * 0x100))

    def test_refuses_what_it_does_not_know(self):
        with self.assertRaises(install.Stop):
            install.check_image(image("reader"))
        with self.assertRaises(install.Stop):
            install.check_image(b"PK" + bytes(0x2000))
        with self.assertRaises(install.Stop):
            install.check_image(image("PaperPitboard"), room=0x1000)
        with self.assertRaises(install.Stop):
            install.find_slots(install.read_table(place(0, 0, 0x10000, 0x100000, "factory")))
        half = self.folder / "half.bin"
        half.write_bytes(bytes(1000))
        with self.assertRaises(install.Stop):
            install.restore(FakeDevice(None, None, note(0, 0)), argparse.Namespace(file=str(half), yes=True))


if __name__ == "__main__":
    unittest.main()
