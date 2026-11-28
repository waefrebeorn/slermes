#!/usr/bin/env python3
"""gen_known_provider_names.py -- regenerate the C copy of _KNOWN_PROVIDER_NAMES.

The C port needs the same provider-name set Python builds at import:

    _KNOWN_PROVIDER_NAMES = set(_PROVIDER_LABELS) | set(_PROVIDER_ALIASES) | {"openrouter", "custom"}

Hand-maintaining that in C drifts. It already had: the C consulted PROVIDER_MODELS[].provider instead --
a MODEL catalogue, not the label set -- so it treated "openai" as a known provider and split
"openai:gpt-4o" into provider="openai", where LIVE Python keeps the whole string as the model under the
current provider ("openai" is genuinely absent from the 141-name set).

Run this after touching _PROVIDER_LABELS / _PROVIDER_ALIASES in hermes_cli/models.py, then recompile
src/hermes_cli/model_catalog.c. The generated block is delimited by GENERATED markers.

Usage: python scripts/gen_known_provider_names.py [--check]
  --check  exit 1 if the C table differs from live Python (CI-friendly), write nothing
"""
from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CARGO = os.path.join(REPO, "src", "hermes_cli", "model_catalog.c")
PYBIN = r"C:\Users\eman5\hermes-agent\.venv\Scripts\python.exe"
WS = (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1"
      r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace")

BEGIN = "/* BEGIN GENERATED _KNOWN_PROVIDER_NAMES */"
END = "/* END GENERATED _KNOWN_PROVIDER_NAMES */"

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from hermes_cli.models import _KNOWN_PROVIDER_NAMES as K
print(json.dumps(sorted(K)))
'''


def live_names() -> list[str]:
    r = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], capture_output=True, text=True)
    if not r.stdout.strip():
        raise SystemExit("could not read _KNOWN_PROVIDER_NAMES: " + r.stderr[-800:])
    return json.loads(r.stdout)


def render(names: list[str]) -> str:
    rows = []
    for i in range(0, len(names), 6):
        rows.append("    " + ", ".join('"%s"' % n for n in names[i:i + 6]) + ",")
    return ("%s\n"
            "static const char *const MC_KNOWN_PROVIDER_NAMES[] = {\n%s\n};\n"
            "%s" % (BEGIN, "\n".join(rows), END))


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()

    names = live_names()
    block = render(names)
    src = open(CARGO, encoding="utf-8").read()

    if BEGIN in src and END in src:
        current = src[src.index(BEGIN):src.index(END) + len(END)]
    else:
        current = ""

    if args.check:
        if current.strip() == block.strip():
            print(f"known provider names: in sync ({len(names)} names)")
            return 0
        print(f"known provider names: OUT OF SYNC -- python has {len(names)}; regenerate with this script",
              file=sys.stderr)
        return 1

    if current.strip() == block.strip():
        print(f"known provider names: already in sync ({len(names)} names)")
        return 0

    if not current:
        print("could not find the generated block in model_catalog.c", file=sys.stderr)
        return 2
    open(CARGO, "w", encoding="utf-8", newline="\n").write(src.replace(current, block))
    print(f"known provider names: wrote {len(names)} names into src/hermes_cli/model_catalog.c")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
