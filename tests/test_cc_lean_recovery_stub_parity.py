#!/usr/bin/env python3
"""Behavioural parity: cc_lean_recovery_stub vs LIVE Python _lean_recovery_stub (+ regex round-trip).

The stub replaces a demoted tail tool result, and a Python regex reads it back later to decide the row is
already summarised (_DEMOTED_STUB_RE). So this string is both model-visible and machine-parsed.

Two defects found against live Python:
  1. THE RECOVERY HINT COULD NOT RECOVER A TOOL ROW. Python emits
         Recover with session_search(query=..., session_id='ID', role_filter='tool', detail='full')
     The C stopped at session_id. Search defaults to user/assistant rows, so the hint as written would not
     find the very tool output it is pointing at -- the same omission as the recovery footer.
  2. THE COUNT WAS NOT GROUPED. Python formats {content_len:,} ("1,234,567"); the C used %ld ("1234567").
     The reader regex accepts [\d,]+ so it still matched, but the stub no longer read like the reference.
  Also: the old code formatted into a 512-byte buffer, truncating a long tool name or session id; now sized
  from snprintf(NULL, 0, ...).

The test asserts both C==Python AND that Python's own _DEMOTED_STUB_RE matches what the C produced, because
a stub that is correct-looking but unrecognisable to the reader would silently re-summarise the row.

Usage: python tests/test_cc_lean_recovery_stub_parity.py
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
_WINLIBS_ROOT = os.path.dirname(os.environ.get("WINLIBS", r"C:\winlibs\mingw64").rstrip("\\/"))
OBJCOPY = os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "objcopy.exe")
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

CASES = [
    ("exec_command", 1500, "sess-1"),
    ("exec_command", 1234567, "sess-1"),
    ("tool", 0, ""),
    ("write_file", 999, ""),
    ("x" * 200, 42, "s" * 300),
    ("bash", 2500, "abc"),
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.context_compressor_tail import _lean_recovery_stub as f, _DEMOTED_STUB_RE
cases = json.load(sys.stdin)
print(json.dumps({"out": [f(a, int(b), c) for a, b, c in cases],
                  "regex_matches": [bool(_DEMOTED_STUB_RE.search(f(a, int(b), c))) for a, b, c in cases]}))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
char *cc_lean_recovery_stub(const char *tool_name, long content_len, const char *session_id);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 4) return 2;
    _setmode(_fileno(stdout), _O_BINARY);
    char *tn = slurp(argv[1]); char *sid = slurp(argv[3]);
    if (!tn || !sid) return 4;
    size_t L = strlen(tn); while (L && (tn[L-1] == '\n' || tn[L-1] == '\r')) tn[--L] = 0;
    L = strlen(sid);       while (L && (sid[L-1] == '\n' || sid[L-1] == '\r')) sid[--L] = 0;
    char *r = cc_lean_recovery_stub(tn, atol(argv[2]), sid);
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
    r = subprocess.run([OBJCOPY, "--globalize-symbol=cc_lean_recovery_stub", glob], capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "lrs_drv.c")
    exe = os.path.join(bindir, "lrs_drv.exe")
    stub = os.path.join(bindir, "lrs_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson"), "-I", ros.path.join(_WINLIBS_ROOT, "extra-inc")]
    # link the REAL regex engine + libtre: regex_* must never be stubbed (a stub makes the harness lie)
    engine = [os.path.join(REPO, "lib", "libregex", "hermes_regex.o"), "-L", ros.path.join(_WINLIBS_ROOT, "extra-libs"), "-ltre"]
    stubs: list[str] = []
    while True:
        extra = [stub] if stubs else []
        cmd = [CC, src, glob] + engine + extra + inc + ["-D_GNU_SOURCE", "-o", exe]
        res = subprocess.run(cmd, capture_output=True, text=True)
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

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(CASES), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    data = json.loads(py.stdout)
    expected, regex_ok = data["out"], data["regex_matches"]

    tf = os.path.join(bindir, "tn.txt")
    sf = os.path.join(bindir, "sid.txt")
    mismatches = 0
    produced = []
    for (tn, n, sid), want in zip(CASES, expected):
        with open(tf, "w", encoding="utf-8", newline="") as fh:
            fh.write(tn)
        with open(sf, "w", encoding="utf-8", newline="") as fh:
            fh.write(sid)
        got = subprocess.run([exe, tf, str(n), sf], capture_output=True).stdout.decode("utf-8", "replace")
        produced.append(got)
        if got != want:
            mismatches += 1
            print(f"MISMATCH {tn[:12]!r} n={n} sid={sid[:10]!r}\n  C ={got[:150]!r}\n  PY={want[:150]!r}")

    # round-trip: Python's own reader regex must recognise what the C wrote
    check = subprocess.run(
        [PYBIN, "-c",
         "import sys,json;sys.path.insert(0,sys.argv[1]);from agent.context_compressor_tail import _DEMOTED_STUB_RE as R;"
         "print(json.dumps([bool(R.search(s)) for s in json.load(sys.stdin)]))", WS],
        input=json.dumps(produced), capture_output=True, text=True)
    recognised = json.loads(check.stdout) if check.stdout.strip() else [False] * len(produced)
    rt_fail = 0
    for s, got, want in zip(produced, recognised, regex_ok):
        if got != want:
            rt_fail += 1
            print(f"ROUND-TRIP MISMATCH: C stub recognised={got}, reference={want}\n  {s[:120]!r}")

    print(f"cc_lean_recovery_stub parity: {len(CASES)} cases, {mismatches} mismatches")
    print(f"  _DEMOTED_STUB_RE recognises every stub: {sum(recognised)}/{len(CASES)} (round-trip failures: {rt_fail})")
    return 1 if (mismatches or rt_fail) else 0


if __name__ == "__main__":
    raise SystemExit(main())
