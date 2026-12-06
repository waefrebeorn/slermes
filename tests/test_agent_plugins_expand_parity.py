#!/usr/bin/env python3
"""Behavioural parity test: ap_expand vs LIVE Python _expand.

Why not a water-cup gate: LIVE Python's _expand takes ``(value: str, plugin_root: Path, data_root: Path)``.
The twin would coerce the roots through ``Path``, and on Windows ``str(Path("C:/x"))`` is ``C:\\x`` -- so the
comparison would silently become a test of the host's path separator rather than of placeholder
substitution. This test passes the SAME root strings to both sides, so the only thing being compared is
the substitution itself. Roots are deliberately separator-free ("ROOT", "DATA") for the same reason.

The bug this covers: the C replaced ``${PLUGIN_ROOT}`` only. ``${PLUGIN_DATA}`` was never substituted --
the function did not even take a data root -- so a manifest using the data placeholder was passed through
with the placeholder intact and the caller then resolved a literal ``${PLUGIN_DATA}/...`` path. It also had
no callers, which is why nothing caught it.

Usage: python tests/test_agent_plugins_expand_parity.py
"""
from __future__ import annotations

import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

ROOT = "ROOT"
DATA = "DATA"

CASES = [
    "${PLUGIN_ROOT}",
    "${PLUGIN_DATA}",
    "${PLUGIN_ROOT}/bin/x",
    "${PLUGIN_DATA}/cache/x",
    "${PLUGIN_ROOT} and ${PLUGIN_DATA}",
    "no placeholders at all",
    "",
    "${PLUGIN_ROOT}",
    "${PLUGIN_ROOT}${PLUGIN_DATA}",
    "${PLUGIN_DATA}${PLUGIN_DATA}",
    "prefix${PLUGIN_DATA}suffix",
    "${PLUGIN_ROOT",              # unterminated: must pass through unchanged
    "${PLUGIN_ROOTS}",            # not a placeholder: unchanged
    "${plugin_root}",             # case sensitive: unchanged
    "x${PLUGIN_DATA}y${PLUGIN_ROOT}z",
]

DRIVER = r"""
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
void ap_expand(const char *value, const char *plugin_root, const char *data_root,
               char *out, size_t out_sz);
int main(int argc, char **argv) {
    if (argc < 4) return 2;
    static char buf[8192];
    ap_expand(argv[1], argv[2], argv[3], buf, sizeof buf);
    printf("%s", buf);
    return 0;
}
"""

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from pathlib import Path
from hermes_cli.agent_plugins import _expand
root, data, values = sys.argv[2], sys.argv[3], json.load(sys.stdin)
print(json.dumps([_expand(v, Path(root), Path(data)) for v in values]))
'''


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    src = os.path.join(bindir, "apexp_drv.c")
    exe = os.path.join(bindir, "apexp_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    obj = os.path.join(REPO, "src", "hermes_cli", "agent_plugins.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/hermes_cli/agent_plugins.c first", file=sys.stderr)
        return 2
    cmd = [CC, src, obj, os.path.join(REPO, "lib", "libjson", "json.c"),
           "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson"), "-D_GNU_SOURCE", "-o", exe]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-1500:], file=sys.stderr)
        return 2

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS, ROOT, DATA],
                        input=json.dumps(CASES), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-1200:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    mismatches = 0
    for value, want in zip(CASES, expected):
        got = subprocess.run([exe, value, ROOT, DATA], capture_output=True, text=True).stdout
        if got != want:
            mismatches += 1
            print(f"MISMATCH {value!r}\n  C ={got!r}\n  PY={want!r}")

    print(f"agent_plugins _expand parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
