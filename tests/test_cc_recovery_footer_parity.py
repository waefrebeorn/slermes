#!/usr/bin/env python3
"""Behavioural parity test: cc_build_recovery_footer vs LIVE Python _build_recovery_footer.

The footer tells the model how to re-access the compacted region ("compaction is deferred retrieval, not
loss"). Two defects against live Python:

  1. MISSING SEARCH ARGUMENTS. Python instructs:
         session_search(query='<keywords>', session_id='ID', role_filter='user,assistant,tool', detail='full')
     The C instruction stopped after session_id, so a model following it would run a differently scoped
     search -- a different role filter and no full-detail flag -- and get a different recovery result from
     the same instruction string.
  2. SILENT TRUNCATION. The C formatted into a fixed 1024-byte buffer; a long session id truncated the
     footer with no error. Now sized from snprintf(NULL, 0, ...).

The expected text is rebuilt from live Python at edit time rather than hand-copied, so the em dash and the
exact argument list cannot drift.

Usage: python tests/test_cc_recovery_footer_parity.py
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

CASES = [("", 7), ("sess-abc", 7), ("sess-abc", 0), ("a" * 3000, 1234567),
         ("id-with-\u00e9", 42), ("x", 1)]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.context_compressor import _build_recovery_footer as f
print(json.dumps([f(a, b) for a, b in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
char *cc_build_recovery_footer(const char *session_id, long region_len);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    _setmode(_fileno(stdout), _O_BINARY);
    char *sid = slurp(argv[1]); if (!sid) return 4;
    size_t L = strlen(sid);
    while (L && (sid[L-1] == '\n' || sid[L-1] == '\r')) sid[--L] = 0;
    char *r = cc_build_recovery_footer(sid, atol(argv[2]));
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
    r = subprocess.run([OBJCOPY, "--globalize-symbol=cc_build_recovery_footer", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "rf_drv.c")
    exe = os.path.join(bindir, "rf_drv.exe")
    stub = os.path.join(bindir, "rf_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson")]
    stubs: list[str] = []
    while True:
        extra = [stub] if stubs else []
        cmd = [CC, src, glob] + extra + inc + ["-D_GNU_SOURCE", "-o", exe]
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

    idfile = os.path.join(bindir, "rf_in.txt")
    mismatches = 0
    for (sid, n), want in zip(CASES, expected):
        with open(idfile, "w", encoding="utf-8", newline="") as fh:
            fh.write(sid)
        got = subprocess.run([exe, idfile, str(n)], capture_output=True).stdout.decode("utf-8", "replace")
        if got != want:
            mismatches += 1
            k = next((i for i in range(min(len(got), len(want))) if got[i] != want[i]),
                     min(len(got), len(want)))
            print(f"MISMATCH sid={sid[:20]!r} n={n} at {k} (lenC={len(got)} lenPY={len(want)})"
                  f"\n  C ={got[max(0, k-40):k+110]!r}\n  PY={want[max(0, k-40):k+110]!r}")

    print(f"cc_build_recovery_footer parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
