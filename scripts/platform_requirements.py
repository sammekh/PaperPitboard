"""Prints the Python packages the installed platform's build scripts import, for "pip install -r".

    python scripts/platform_requirements.py [~/.platformio]

The platform lists them itself, but doesn't always install them where they are needed.
"""
import ast
import sys
from pathlib import Path

core = Path(sys.argv[1] if len(sys.argv) > 1 else Path.home() / ".platformio")
source = (core / "platforms" / "espressif32" / "builder" / "penv_setup.py").read_text(encoding="utf-8")
for node in ast.parse(source).body:
    if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", "") == "python_deps":
        for name, version in ast.literal_eval(node.value).items():
            if name != "pioarduino":  # the core itself, installed before in the right version
                print(name + version)
        break
else:
    sys.exit("No list of packages in the platform any more")
