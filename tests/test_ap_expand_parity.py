#!/usr/bin/env python3
"""Parity: ap_expand vs live Python _expand / _PLACEHOLDER_RE (hermes_cli/agent_plugins.py).

Python:
    replacements = {"PLUGIN_ROOT": str(plugin_root), "PLUGIN_DATA": str(data_root)}
    _PLACEHOLDER_RE = re.compile(r"\\$\\{(PLUGIN_ROOT|PLUGIN_DATA)\\}")
    return _PLACEHOLDER_RE.sub(lambda m: replacements[m.group(1)], value)

The C previously knew only ${PLUGIN_ROOT}, so a manifest using the data placeholder kept a literal
"${PLUGIN_DATA}/..." path. Both placeholders now expand and the result matches Python on 8/8 inputs, including
adjacent placeholders with no separator and an unknown ${UNKNOWN} which both sides leave untouched.

THE REAL REMAINING GAP IS WIRING, NOT CORRECTNESS: ap_expand still has exactly one caller in the tree -- a
watercup gate harness. No production path calls it, so manifest placeholder expansion is verified but not
actually in use. This test therefore proves the function is right; it does not prove plugins work. Wire the
manifest loader (passing BOTH the plugin root and the per-plugin data root) before treating expansion as done.

Usage: python tests/test_ap_expand_parity.py
"""
from __future__ import annotations

import json
import os
import re
import shutil
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
OBJCOPY = os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "objcopy.exe")
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

VALUES = [
    "${PLUGIN_ROOT}/scripts/x.py",
    "${PLUGIN_DATA}/state",
    "a ${PLUGIN_ROOT} b ${PLUGIN_DATA}",
    "no placeholders",
    "${PLUGIN_ROOT}${PLUGIN_DATA}",   # adjacent, no separator
    "${UNKNOWN}/x",                  # not a placeholder: both sides leave it literal
    "",
    "${PLUGIN_DATA}",
]
ROOT, DATA = "ROOT", "DATA"

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from hermes_cli import agent_plugins as m
vals = json.load(sys.stdin)
root, data = sys.argv[2], sys.argv[3]
rep = {"PLUGIN_ROOT": root, "PLUGIN_DATA": data}
print(json.dumps([m._PLACEHOLDER_RE.sub(lambda mm: rep[mm.group(1)], v) for v in vals]))
'''

DRIVER_FMT = r"""
#include <stdio.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#ifndef _O_BINARY
#define _O_BINARY O_BINARY
#endif
void ap_expand(const char *value, const char *plugin_root, const char *data_root, char *out, size_t out_sz);
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
int main(void) {
    _setmode(_fileno(stdout), _O_BINARY);
    char buf[512];
    const char *vals[@N@] = {@VALS@};
    for (int i = 0; i < @N@; i++) {
        buf[0] = 0;
        ap_expand(vals[i], "ROOT", "DATA", buf, sizeof buf);
        fwrite(buf, 1, strlen(buf), stdout);
        fputc('\n', stdout);
    }
    return 0;
}
"""


def c_literal(v: str) -> str:
    out = v.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")
    return f'"{out}"'


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(bindir, "ap_parity.o")
    src_obj = os.path.join(REPO, "src", "hermes_cli", "agent_plugins.o")
    if not os.path.isfile(src_obj):
        print(f"missing {src_obj}; build src/hermes_cli/agent_plugins.c first", file=sys.stderr)
        return 2
    shutil.copyfile(src_obj, obj)
    subprocess.run([OBJCOPY, "--globalize-symbol=ap_expand", obj], capture_output=True)

    drv_src = (DRIVER_FMT.replace("@N@", str(len(VALUES)))
                         .replace("@VALS@", ", ".join(c_literal(v) for v in VALUES)))
    drv = os.path.join(bindir, "ap_drv.c")
    exe = os.path.join(bindir, "ap_drv.exe")
    stub = os.path.join(bindir, "ap_stubs.c")
    with open(drv, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(drv_src)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib")]
    stubs: list[str] = []
    while True:
        extra = [stub] if stubs else []
        res = subprocess.run([CC, drv, obj] + extra + inc + ["-D_GNU_SOURCE", "-o", exe],
                             capture_output=True, text=True)
        if res.returncode == 0:
            break
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        missing = [m for m in missing if m not in stubs and not m.startswith("regex_")]
        if not missing:
            print("cannot link:\n" + res.stderr[-1200:], file=sys.stderr)
            return 2
        stubs += missing
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))

    out = subprocess.run([exe], capture_output=True).stdout.decode("utf-8", "replace").split("\n")
    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS, ROOT, DATA], input=json.dumps(VALUES),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    want = json.loads(py.stdout)
    bad = 0
    for i, (got, exp) in enumerate(zip(out, want)):
        if got != exp:
            bad += 1
            print(f"MISMATCH [{i}] {VALUES[i]!r}: C={got!r} PY={exp!r}")
    print(f"ap_expand parity: {len(want) - bad}/{len(want)}")
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
