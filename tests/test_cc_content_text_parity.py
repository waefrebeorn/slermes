#!/usr/bin/env python3
"""Behavioural parity test: context_compressor_content_text vs LIVE Python _content_text_for_contains.

This is the "best-effort text view" used for SUBSTRING CHECKS -- session_rules/turns.py builds
_starts_with_summary_prefix and friends on it. A wrong character here changes which rules match.

Findings:
  * BOOLEAN BODIES. Python falls through to str(content), and str(True) is "True". The C serialized it as
    "true". Any contains-check against a boolean body therefore disagreed with the reference. Fixed.
  * The list path (falsy/empty parts filtered, "\n" join) and the string/None paths already matched.

TEST-METHOD FINDING, kept as a caution: the first run reported the separator as "\r\n" because the driver
wrote to stdout in TEXT mode and Windows translated "\n". The C was right and the harness was wrong. The
driver now sets _O_BINARY and compares exact bytes -- never compare a Windows program's stdout without
doing this.

Known divergence, asserted in reverse: for content that is neither string, list nor bool (a bare dict),
Python uses the REPR ({"a": 1} -> 8 chars) and the C uses compact JSON (7). Not reachable as message
content; the test asserts the difference still exists so a stale note gets flagged.

Usage: python tests/test_cc_content_text_parity.py
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
OBJCOPY = os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "objcopy.exe")
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

SUPPORTED = [
    "plain",
    "",
    None,
    7,
    True,
    False,
    [{"type": "text", "text": "a"}, {"type": "text", "text": "b"}],
    ["raw", {"text": "dict"}],
    [{"text": ""}, {"text": "x"}],
    [7, {"text": "y"}],
    [{"type": "image"}],
    [{"text": 7}],
    [],
]
KNOWN_DIVERGENT = [{"a": 1}]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from session_rules.turns import _content_text_for_contains as f
print(json.dumps([f(c) for c in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
char *context_compressor_content_text(const json_t *content);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    _setmode(_fileno(stdout), _O_BINARY);   /* exact bytes: no CRLF translation */
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *j = json_parse(in, NULL);
    char *r = context_compressor_content_text(j);
    if (!r) { fputs("\001NULL", stdout); return 0; }
    fwrite(r, 1, strlen(r), stdout);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "context.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/agent/context.c first", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "ctx_glob.o")
    shutil_obj = glob
    import shutil
    shutil.copyfile(obj, shutil_obj)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=context_compressor_content_text", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "ctxt_drv.c")
    exe = os.path.join(bindir, "ctxt_drv.exe")
    stub = os.path.join(bindir, "ctxt_stubs.c")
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

    cases = SUPPORTED + KNOWN_DIVERGENT
    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(cases), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    casefile = os.path.join(bindir, "ctxt_in.json")
    mismatches = 0
    for case, want in zip(SUPPORTED, expected[:len(SUPPORTED)]):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        got = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        if got != want:
            mismatches += 1
            print(f"MISMATCH in={str(case)[:46]}\n  C ={got!r}\n  PY={want!r}")

    stale = 0
    for case, want in zip(KNOWN_DIVERGENT, expected[len(SUPPORTED):]):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        got = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        if got == want:
            stale += 1
            print(f"NOTE STALE: {case} now matches Python; the documented divergence is gone")

    print(f"context_compressor_content_text parity: {len(SUPPORTED)} supported cases, {mismatches} mismatches")
    print(f"  known-divergent cases that still differ: {len(KNOWN_DIVERGENT) - stale}/{len(KNOWN_DIVERGENT)}")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
