#!/usr/bin/env python3
"""Parity: es_build_error_surface_from_result vs live Python build_error_surface_from_result.

LINKS THE REAL DEPENDENCIES on purpose. An earlier measurement of this function reported "returns NULL for
every failure input" -- it was the harness: the driver had been stub-linked without lib/libjson/json.c, so
json_object() was a hard-coded 0 and es_surface() built nothing. On a function that builds a structure, a
stubbed constructor is indistinguishable from a function that builds nothing. libjson and the real disk-full
detector (hermes_state.o) are therefore linked here, and any remaining stub is PRINTED so a future reader can
see what is still fake.

Measured: 8/8 exact value agreement -- full dict equality, not just key sets -- across:
  * no failure signal                        -> None
  * plain error text                         -> provider/unknown
  * failure_reason auth                      -> auth layer, non-retryable
  * billing_block                            -> None (needs a usage window message)
  * failure_reason timeout                   -> transport/provider
  * disk full ("No space left on device")    -> disk layer, disk_full, non-retryable
  * disk full ("disk full")                  -> disk layer
  * disk full ("ENOSPC")                     -> disk layer

STILL UNVERIFIED: build_error_surface_from_exception's classifier-derived message (classify_api_error was
unavailable in this link). That is a separate entry point and a separate test.

Usage: python tests/test_error_surface_parity.py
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

CASES = [
    {},
    {"error": "boom"},
    {"failure_reason": "auth"},
    {"billing_block": True},
    {"failure_reason": "timeout"},
    {"error": "No space left on device"},
    {"error": "disk full"},
    {"error": "ENOSPC"},
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.error_surface import build_error_surface_from_result as f
print(json.dumps([f(c) for c in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json.h"
json_t *es_build_error_surface_from_result(const json_t *result, const char *provider, const char *model);
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = 0;
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *j = json_parse(in, NULL);
    json_t *out = es_build_error_surface_from_result(j, "", "");
    if (!out) { printf("None"); return 0; }
    char *s = json_serialize(out);
    printf("%s", s ? s : "{}");
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    src_obj = os.path.join(REPO, "src", "agent", "error_surface.o")
    hs = os.path.join(REPO, "src", "persistence", "sqlite", "_state", "hermes_state.o")
    for f in (src_obj, hs):
        if not os.path.isfile(f):
            print(f"missing {f}", file=sys.stderr)
            return 2
    obj = os.path.join(bindir, "es_parity.o")
    shutil.copyfile(src_obj, obj)
    subprocess.run([OBJCOPY, "--globalize-symbol=es_build_error_surface_from_result", obj], capture_output=True)

    src = os.path.join(bindir, "es_parity_drv.c")
    exe = os.path.join(bindir, "es_parity.exe")
    stub = os.path.join(bindir, "es_parity_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson"), "-I", os.path.join(REPO, "src"),
           "-I", os.path.join(REPO, "src", "persistence", "sqlite", "_state")]
    objs = [obj, os.path.join(REPO, "lib", "libjson", "json.c"), hs]
    stubs: list[str] = []
    while True:
        extra = [stub] if stubs else []
        res = subprocess.run([CC, src] + objs + extra + inc + ["-D_GNU_SOURCE", "-o", exe],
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

    # Fakes that must never be present, because they fabricate the very values under test.
    fatal = [s for s in stubs if s in ("json_object", "json_set", "hs_is_disk_full_error")]
    if fatal:
        print(f"REFUSING: harness stubbed {fatal}", file=sys.stderr)
        return 2
    if stubs:
        print(f"(remaining stubs, not on the measured paths: {', '.join(stubs)})")

    expect = json.loads(subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(CASES),
                                       capture_output=True, text=True).stdout)
    casefile = os.path.join(bindir, "es_parity_in.json")
    bad = 0
    for case, want in zip(CASES, expect):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        raw = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        try:
            got = None if raw == "None" else json.loads(raw)
        except json.JSONDecodeError:
            got = raw
        if got != want:
            bad += 1
            print(f"MISMATCH {json.dumps(case)[:44]}\n  C ={json.dumps(got)}\n  PY={json.dumps(want)}")
    print(f"error_surface parity: {len(CASES) - bad}/{len(CASES)} (exact values)")
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
