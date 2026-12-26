"""Builds and runs the tests on this computer; no device needed.

    python test/run.py                 everything
    python test/run.py Replay          only tests with "Replay" in their name

Needs a C++20 compiler: g++, clang++, or "python -m pip install ziglang".
Set CXX to use another one.
"""
import argparse
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

TEST = Path(__file__).resolve().parent
ROOT = TEST.parent
BUILD = ROOT / "build" / "test"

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
    flags = ["-O1", "-g", "-Wall", "-Wextra", "-Wno-unused-private-field",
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


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("filter", nargs="?", default="")
    args = ap.parse_args()
    if not args.filter and subprocess.run([sys.executable, str(TEST / "test_install.py"), "--buffer"]).returncode:
        sys.exit("The install script's tests failed.")
    code = subprocess.run([str(build()), *([args.filter] if args.filter else [])]).returncode
    if code < 0 or code > 1:
        sys.exit(f"The tests crashed ({code}).")
    sys.exit(code)


if __name__ == "__main__":
    main()
