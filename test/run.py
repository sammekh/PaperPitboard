"""Builds and runs the tests on this computer; no device needed.

    python test/run.py                 everything
    python test/run.py Replay          only tests with "Replay" in their name
    python test/run.py --accept        take the new pictures as the right ones

Needs a C++20 compiler: g++, clang++, or "python -m pip install ziglang".
Set CXX to use another one. The pictures of the screens are compared with those in
test/images; for each one that differs, build/test/diff shows both.
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

TEST = Path(__file__).resolve().parent
ROOT = TEST.parent
BUILD = ROOT / "build" / "test"
IMAGES = TEST / "images"

# What needs the device itself.
DEVICE_ONLY = {"main.cpp", "Store.cpp", "NetTask.cpp", "HttpSource.cpp", "SetupPortal.cpp"}
DEVICE_LIBS = {"hal", "DnsServer"}


def compiler():
    if os.environ.get("CXX"):
        return os.environ["CXX"].split()
    for name in ("g++", "clang++"):
        if shutil.which(name):
            return [name]
    try:
        import ziglang  # noqa: F401
    except ImportError:
        sys.exit("No C++ compiler found. Install g++ or clang++, or run: python -m pip install ziglang")
    return [sys.executable, "-m", "ziglang", "c++"]


def newest_header():
    folders = [ROOT / "lib", ROOT / "src", TEST]
    return max(h.stat().st_mtime for f in folders for h in f.rglob("*.h"))


def build():
    libs = sorted(p for p in (ROOT / "lib").iterdir() if p.is_dir())
    sources = [s for p in libs if p.name not in DEVICE_LIBS for s in [*p.glob("*.cpp"), *p.glob("*.c")]]
    sources += [s for s in (ROOT / "src").rglob("*.cpp") if s.name not in DEVICE_ONLY]
    sources += [*TEST.glob("*.cpp"), *(TEST / "support").glob("*.cpp")]
    flags = ["-O1", "-g", "-ffp-contract=off", "-Wall", "-Wextra", "-Wno-unused-private-field",
             "-include", str(TEST / "support" / "Shim.h"),
             *[f"-I{p}" for p in libs if p.name != "DnsServer"], f"-I{ROOT / 'src'}",
             f"-I{TEST}"]
    cxx, objects = compiler(), BUILD / "obj"
    objects.mkdir(parents=True, exist_ok=True)
    headers = newest_header()
    todo, all_objects = [], []
    for s in sources:
        o = objects / ("_".join(s.relative_to(ROOT).with_suffix(".o").parts))
        all_objects.append(str(o))
        if not o.exists() or o.stat().st_mtime < max(s.stat().st_mtime, headers):
            language = ["-x", "c", "-std=c11"] if s.suffix == ".c" else ["-std=c++20"]
            todo.append([*cxx, *language, *flags, "-c", str(s), "-o", str(o)])

    def run(command):
        r = subprocess.run(command, capture_output=True, text=True, encoding="utf-8", errors="replace")
        return r.returncode, r.stderr

    if todo:
        print(f"Building {len(todo)} files...")
    with ThreadPoolExecutor(max_workers=os.cpu_count()) as pool:
        results = list(pool.map(run, todo))
    for _, text in results:
        if text.strip():
            print(text)
    if any(code for code, _ in results):
        sys.exit("The tests didn't build.")
    program = BUILD / ("tests.exe" if os.name == "nt" else "tests")
    code, text = run([*cxx, *all_objects, "-o", str(program)])
    if code:
        sys.exit(text)
    return program


# ---------------------------------------------------------------- pictures: 1 bit per pixel, 1 = black in PBM

def read_pbm(path):
    data = path.read_bytes()
    _, size, bits = data.split(b"\n", 2)
    w, h = map(int, size.split())
    return w, h, bits


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def write_png(path, w, h, bits):
    stride = (w + 7) // 8
    rows = b"".join(b"\0" + bytes(255 - b for b in bits[y * stride:(y + 1) * stride]) for y in range(h))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 1, 0, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def read_png(path):  # only those written above
    data, at, idat, w, h = path.read_bytes(), 8, b"", 0, 0
    while at < len(data):
        n, kind = struct.unpack(">I4s", data[at:at + 8])
        body = data[at + 8:at + 8 + n]
        if kind == b"IHDR":
            w, h = struct.unpack(">II", body[:8])
        if kind == b"IDAT":
            idat += body
        at += 12 + n
    rows, stride = zlib.decompress(idat), (w + 7) // 8
    return w, h, b"".join(bytes(255 - b for b in rows[y * (stride + 1) + 1:(y + 1) * (stride + 1)]) for y in range(h))


def compare(accept, everything):
    diff = BUILD / "diff"
    shutil.rmtree(diff, ignore_errors=True)
    bad = 0
    new = sorted((BUILD / "pictures").glob("*.pbm"))
    for p in new:
        w, h, bits = read_pbm(p)
        known = IMAGES / f"{p.stem}.png"
        if known.exists() and read_png(known) == (w, h, bits):
            continue
        if accept:
            write_png(known, w, h, bits)
            print("accepted", p.stem)
            continue
        bad += 1
        write_png(diff / f"{p.stem}_new.png", w, h, bits)
        if known.exists():
            shutil.copy(known, diff / f"{p.stem}_expected.png")
            before = read_png(known)[2]
            print(f"{p.stem}: {sum((a ^ b).bit_count() for a, b in zip(bits, before))} pixels differ")
        else:
            print(f"{p.stem}: a new picture")
    if everything:
        for known in IMAGES.glob("*.png"):
            if known.stem not in {p.stem for p in new}:
                if accept:
                    known.unlink()
                else:
                    bad += 1
                    print(f"{known.stem}: no test draws it any more")
    if bad:
        print(f"{bad} of {len(new)} pictures differ, see {diff}. If they are right: python test/run.py --accept")
    else:
        print(f"{len(new)} pictures are right")
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("filter", nargs="?", default="")
    ap.add_argument("--accept", action="store_true")
    args = ap.parse_args()
    if not args.filter and subprocess.run([sys.executable, str(TEST / "test_install.py"), "--buffer"]).returncode:
        sys.exit("The install script's tests failed.")
    program = build()
    pictures = BUILD / "pictures"
    shutil.rmtree(pictures, ignore_errors=True)
    pictures.mkdir(parents=True)
    code = subprocess.run([str(program), str(pictures), *([args.filter] if args.filter else [])]).returncode
    if code < 0 or code > 1:
        sys.exit(f"The tests crashed ({code}).")
    sys.exit(1 if compare(args.accept, not args.filter) or code else 0)


if __name__ == "__main__":
    main()
