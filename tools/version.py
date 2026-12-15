#!/usr/bin/env python3
"""Check or set the mod version everywhere it is written.

    python tools/version.py            check that all copies match; print it
    python tools/version.py 0.1.0      set every copy to 0.1.0, then check
"""
import json
import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
SEMVER = r"[0-9]+\.[0-9]+\.[0-9]+(?:-[0-9A-Za-z.-]+)?"

# (file, pattern whose group 2 is the version). Groups 1 and 3 are kept on --set.
SOURCES = [
    ("openrac-mod.json", r'^(\s*"version":\s*")(' + SEMVER + r')(",?)$'),
    ("src/mod.cpp", r'^(OPENRAC_MOD_CPP\("[^"]+",\s*")(' + SEMVER + r')("\s*,)'),
    ("README.md", r"^(# .* — )(" + SEMVER + r")()$"),
]


def find(name, pattern):
    text = (root / name).read_text(encoding="utf-8")
    matches = list(re.finditer(pattern, text, re.MULTILINE))
    if len(matches) != 1:
        sys.exit(f"{name}: expected one version, found {len(matches)}")
    return text, matches[0]


def main():
    if len(sys.argv) > 2:
        sys.exit(__doc__)
    if len(sys.argv) == 2:
        new = sys.argv[1].removeprefix("v")
        if not re.fullmatch(SEMVER, new):
            sys.exit(f"Not a valid version: {new}")
        for name, pattern in SOURCES:
            text, m = find(name, pattern)
            text = text[: m.start(2)] + new + text[m.end(2):]
            # newline="" keeps each file's existing line endings.
            with open(root / name, "w", encoding="utf-8", newline="") as f:
                f.write(text)

    found = {name: find(name, pattern)[1].group(2) for name, pattern in SOURCES}
    manifest = json.loads((root / "openrac-mod.json").read_text(encoding="utf-8"))["version"]
    found["openrac-mod.json (parsed)"] = manifest
    if len(set(found.values())) != 1:
        for name, version in found.items():
            print(f"  {name}: {version}", file=sys.stderr)
        sys.exit("Version mismatch")
    print(manifest)


if __name__ == "__main__":
    main()
