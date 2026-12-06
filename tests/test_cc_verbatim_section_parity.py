#!/usr/bin/env python3
"""Behavioural parity test: cc_build_verbatim_user_section vs LIVE Python.

This renders the "real user messages, verbatim" section of a compaction summary -- the part that tells the
model these are the user's ACTUAL WORDS. Three defects were found against live Python:

  1. TRUNCATION MARKER WAS FAKE. Python truncates through elide() (agent/compression_marker.py), which
     emits a structured, deliberately non-imitable marker carrying ACCURATE omitted/total counts:
         <<HERMES-CONTEXT-COMPRESSION: 4,095 of 8,000 chars omitted here by Hermes's context compressor.>>
     The C appended a hardcoded " ...[truncated]" with no counts. Every truncated user message differed.
  2. NO MARKER-ROOM GUARD. Python skips the item entirely when the leftover budget cannot hold the widest
     marker plus content (remaining <= ELISION_MARKER_MAX_LEN = 115), so a marker-only quote never
     overshoots the budget. The C emitted the line anyway.
  3. PARTS-LIST BODIES WERE DROPPED SILENTLY. The loop passed the RAW content object to
     cc_synthetic_user_row, which returns true for anything that is not a JSON string; Python flattens to
     text FIRST and tests that. So every list/parts user message was classified synthetic and vanished
     from the verbatim section.
  Also: budget accounting now uses code points (Python len()) and counts the ELIDED length, and the head is
  rstripped before the marker, as Python does.

A bug inside the fix itself is recorded: the first thousands-grouping counted emitted digits from the LEFT
and produced "409,5" / "800,0". Grouping must run from the right, skipping the leading digit.

Usage: python tests/test_cc_verbatim_section_parity.py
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


def U(c):
    return [{"role": "user", "content": c}]


CASES = [
    U("short hello"),
    U("y" * 500),
    U("line one\nline two"),
    U("caf\u00e9 \u2014 \u00fcn\u00efcode " + "z" * 300),
    [{"role": "user", "content": "first"}, {"role": "assistant", "content": "ok"},
     {"role": "user", "content": "second"}],
    [{"role": "assistant", "content": "only assistant"}],
    [],
    U([{"type": "text", "text": "parts text"}]),
    U("  padded  "),
    U("[System: synthetic row"),
    U("[OUT-OF-BAND USER MESSAGE x"),
    [{"role": "user", "content": "m{:02d} ".format(i) + "a" * 400} for i in range(12)],
    U("*" * 8000),      # one comma group
    U("*" * 12345),     # two comma groups
    U("*" * 1000),
    U("*" * 999),
    U("*" * 1234),
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.context_compressor import _build_verbatim_user_section as f
print(json.dumps([f(t) for t in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
char *cc_build_verbatim_user_section(json_t *turns);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    _setmode(_fileno(stdout), _O_BINARY);
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *j = json_parse(in, NULL);
    char *r = cc_build_verbatim_user_section(j);
    if (!r) { fputs("\001NULL", stdout); return 0; }
    fwrite(r, 1, strlen(r), stdout);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "context_compressor_pure.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/agent/context_compressor_pure.c first", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "cc_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=cc_build_verbatim_user_section", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "vus_drv.c")
    exe = os.path.join(bindir, "vus_drv.exe")
    stub = os.path.join(bindir, "vus_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson")]
    jsonc = os.path.join(REPO, "lib", "libjson", "json.c")
    stubs: list[str] = []
    while True:
        extra = [stub] if stubs else []
        cmd = [CC, src, glob, jsonc] + extra + inc + ["-D_GNU_SOURCE", "-o", exe]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode == 0:
            break
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        missing = [m for m in missing if m not in stubs]
        if not missing:
            print("cannot link:\n" + res.stderr[-1200:], file=sys.stderr)
            return 2
        stubs += missing
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(CASES), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    casefile = os.path.join(bindir, "vus_in.json")
    mismatches = 0
    for case, want in zip(CASES, expected):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        got = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        if got != want:
            mismatches += 1
            k = next((i for i in range(min(len(got), len(want))) if got[i] != want[i]),
                     min(len(got), len(want)))
            print(f"MISMATCH in={str(case)[:34]} at {k}"
                  f"\n  C ={got[max(0, k-45):k+95]!r}\n  PY={want[max(0, k-45):k+95]!r}")

    print(f"cc_build_verbatim_user_section parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
