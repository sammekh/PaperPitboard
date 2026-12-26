"""Shared by the data scripts: cached fetches from Jolpica-F1 and OpenF1, and the circuits.

Answers are kept in scripts/.cache (or in $PITBOARD_CACHE), so a second run is
quick and kind to the services.
"""
import json
import os
import time
import urllib.error
import urllib.request
from datetime import datetime
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
DATA = ROOT / "lib" / "F1Data"
CACHE = Path(os.environ.get("PITBOARD_CACHE", HERE / ".cache"))
AGENT = {"User-Agent": "PaperPitboard-build"}

# Jolpica-F1 circuitId: (short name, outline in f1-circuits, town, race laps, metres)
CIRCUITS = {
    "albert_park": ("Australia", "au-1953", "Melbourne", 58, 5278),
    "shanghai": ("China", "cn-2004", "Shanghai", 56, 5451),
    "suzuka": ("Japan", "jp-1962", "Suzuka", 53, 5807),
    "bahrain": ("Bahrain", "bh-2002", "Sakhir", 57, 5412),
    "jeddah": ("Saudi Arabia", "sa-2021", "Jeddah", 50, 6175),
    "miami": ("Miami", "us-2022", "Miami", 57, 5412),
    "villeneuve": ("Canada", "ca-1978", "Montreal", 68, 4361),
    "monaco": ("Monaco", "mc-1929", "Monaco", 78, 3337),
    "catalunya": ("Barcelona", "es-1991", "Montmel\u00f3", 66, 4657),
    "red_bull_ring": ("Austria", "at-1969", "Spielberg", 71, 4318),
    "silverstone": ("Great Britain", "gb-1948", "Silverstone", 52, 5891),
    "spa": ("Belgium", "be-1925", "Spa Francorchamps", 44, 7004),
    "hungaroring": ("Hungary", "hu-1986", "Budapest", 70, 4381),
    "zandvoort": ("Netherlands", "nl-1948", "Zandvoort", 72, 4259),
    "monza": ("Italy", "it-1922", "Monza", 53, 5793),
    "madring": ("Spain", "es-2026", "Madrid", 57, 5474),
    "baku": ("Azerbaijan", "az-2016", "Baku", 51, 6003),
    "sepang": ("Malaysia", "my-1999", "Sepang", 56, 5543),
    "marina_bay": ("Singapore", "sg-2008", "Singapore", 62, 4928),
    "americas": ("United States", "us-2012", "Austin", 56, 5514),
    "rodriguez": ("Mexico", "mx-1962", "Mexico City", 71, 4304),
    "interlagos": ("Brazil", "br-1940", "S\u00e3o Paulo", 71, 4309),
    "vegas": ("Las Vegas", "us-2023", "Las Vegas", 50, 6201),
    "losail": ("Qatar", "qa-2004", "Lusail", 57, 5380),
    "yas_marina": ("Abu Dhabi", "ae-2009", "Yas Marina", 58, 5281),
    "portimao": ("Portugal", "pt-2008", "Portim\u00e3o", 66, 4653),
    "istanbul": ("T\u00fcrkiye", "tr-2005", "Istanbul", 58, 5338),
    "imola": ("Imola", "it-1953", "Imola", 63, 4909),
    # Only in races before 2023.
    "hockenheimring": ("Hockenheim", "de-1932", "Hockenheim", 67, 4574),
    "nurburgring": ("N\u00fcrburgring", "de-1927", "N\u00fcrburg", 60, 5148),
    "magny_cours": ("Magny-Cours", "fr-1960", "Magny-Cours", 70, 4411),
    "indianapolis": ("Indianapolis", "us-1909", "Indianapolis", 73, 4192),
    "ricard": ("Paul Ricard", "fr-1969", "Le Castellet", 53, 5842),
    "sochi": ("Sochi", "ru-2014", "Sochi", 53, 5848),
    "mugello": ("Mugello", "it-1914", "Mugello", 59, 5245),
    # No outline: drawn as an oval.
    "fuji": ("Fuji", None, "Oyama", 67, 4563), "valencia": ("Valencia", None, "Valencia", 57, 5419),
    "yeongam": ("Korea", None, "Yeongam", 55, 5615), "buddh": ("India", None, "Greater Noida", 60, 5125),
}
SHORT_TEAMS = {"RB F1 Team": "Racing Bulls", "Alpine F1 Team": "Alpine", "Haas F1 Team": "Haas",
               "Cadillac F1 Team": "Cadillac"}


def fetch(url, key, pause):
    CACHE.mkdir(parents=True, exist_ok=True)
    f = CACHE / key
    if not f.exists():
        for wait in (pause, 5, 15, 30, 60, 120):
            time.sleep(wait)
            try:
                f.write_bytes(urllib.request.urlopen(urllib.request.Request(url, headers=AGENT), timeout=60).read())
                break
            except urllib.error.HTTPError as e:
                if e.code not in (429, 502, 503):
                    raise
        else:
            raise SystemExit(f"keeps refusing: {url}")
    return f.read_bytes()


def _key(prefix, path):
    for a, b in (("/", "_"), ("?", "_"), ("&", "_"), ("=", ""), (">", "gt"), ("<", "lt"), (":", "")):
        path = path.replace(a, b)
    return prefix + path + ".json"


def jolpica(path):
    return json.loads(fetch("https://api.jolpi.ca/ergast/f1/" + path, _key("j_", path), 0.6))["MRData"]


def openf1(path):
    return json.loads(fetch("https://api.openf1.org/v1/" + path, _key("o_", path), 2.2))


def ms(s):  # "1:32.345" -> 92345
    minutes, _, rest = s.rpartition(":")
    return round((int(minutes or 0) * 60 + float(rest)) * 1000)


def iso(s):
    return datetime.fromisoformat(s.replace("Z", "+00:00"))


def c_str(s):
    """A C string literal; letters beyond ASCII as octal, which can't run into the next character."""
    s = s.replace("\\", "\\\\").replace('"', '\\"')
    return '"' + "".join(c if ord(c) < 128 else "".join(f"\\{b:03o}" for b in c.encode()) for c in s) + '"'


def write(name, lines):
    (DATA / name).write_text("\n".join(lines), encoding="utf-8", newline="\n")
