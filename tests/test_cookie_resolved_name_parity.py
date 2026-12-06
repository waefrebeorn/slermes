#!/usr/bin/env python3
"""Behavioural parity test: dash_resolved_name vs LIVE Python cookies._resolved_name.

Python:
    def _resolved_name(bare: str, *, use_https: bool, prefix: str) -> str:
        if not use_https: return bare
        return f"__Secure-{bare}" if prefix else f"__Host-{bare}"

The C matched that logic on reading, and measurement confirms it over the full cross-product of
(3 bare names) x (https on/off) x (4 prefixes), including a 40-character bare name and prefixes that are
not cookie prefixes at all.

This gate existed with literal-only cups, so nothing had ever driven the function; the test is what turns
"looks right" into a verdict. The `prefix` argument is only tested for emptiness, which is why an arbitrary
"p" behaves exactly like "__Host-".

Usage: python tests/test_cookie_resolved_name_parity.py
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

BARES = ["hermes_session", "h", "x" * 40]
HTTPS = [0, 1]
PREFIXES = ["", "__Host-", "__Secure-", "p"]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
void dash_resolved_name(const char *bare, int use_https, const char *prefix, char *out, size_t cap);
int main(int argc, char **argv) {
    if (argc < 4) return 2;
    static char out[4096];
    dash_resolved_name(argv[1], atoi(argv[2]), argv[3], out, sizeof out);
    printf("%s", out);
    return 0;
}
"""

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from hermes_cli.dashboard_auth.cookies import _resolved_name
cases = json.load(sys.stdin)
print(json.dumps([_resolved_name(b, use_https=bool(h), prefix=p) for b, h, p in cases]))
'''


def main() -> int:
    cases = [(b, h, p) for b in BARES for h in HTTPS for p in PREFIXES]
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    src = os.path.join(bindir, "drn_drv.c")
    exe = os.path.join(bindir, "drn_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    obj = os.path.join(REPO, "src", "hermes_cli", "dashboard_auth", "dashboard_auth_cookies.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile dashboard_auth_cookies.c first", file=sys.stderr)
        return 2
    r = subprocess.run([CC, src, obj, "-I", os.path.join(REPO, "include"), "-D_GNU_SOURCE", "-o", exe],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-1200:], file=sys.stderr)
        return 2

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(cases),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-1000:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    mismatches = 0
    for (bare, https, prefix), want in zip(cases, expected):
        got = subprocess.run([exe, bare, str(https), prefix], capture_output=True, text=True).stdout
        if got != want:
            mismatches += 1
            print(f"MISMATCH bare={bare!r} https={https} prefix={prefix!r}\n  C ={got!r}\n  PY={want!r}")
    print(f"_resolved_name parity: {len(cases)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
