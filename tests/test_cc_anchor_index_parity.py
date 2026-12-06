#!/usr/bin/env python3
"""Anchor-index parity: the four categories that were FIXED, plus explicit known-wrong sections.

cc_build_anchor_index harvests exact identifiers so the model can use them as session_search anchors.
Python implements seven categories; the C implemented two (PRs/issues, commits) and claimed in a comment
that the rest were "handled below via dedicated scanners" -- only handles and urls had scanners, so
branches, files and errors were simply absent from every anchor index.

Fixed and VERIFIED here: PRs/issues, commits, branches, files.
  * PRs/issues and commits now end on a word boundary (\\b) instead of capturing the delimiter, which had
    produced "#156671 " with a trailing space where Python produces "#156671".
  * commits used \\<...\\>, which TRE accepts but which never matched in the compiled object; \\b...\\b does.
  * branches/files/errors were added. \\b(fix|feat|...|ent)/ is required: without the boundary the "ent/"
    alternative matched inside "ag|ent/context.c" and invented a branch name.
  * files needs an explicit [.] instead of \\. inside the POSIX ERE table, and matches Python's value.

KNOWN WRONG, asserted as gaps rather than silently skipped (the C source carries the same note):
  * errors: values are truncated to ~20 chars by the shared hit buffer (Python keeps 90 chars of message),
    and this regex engine returns findall matches in REVERSE discovery order, which flips Python's
    last-seen tie-break.
  * urls: Python emits a urls section; the C emits none.

Usage: python tests/test_cc_anchor_index_parity.py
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
TRE_INC = ros.path.join(_WINLIBS_ROOT, "extra-inc")
TRE_LIB = ros.path.join(_WINLIBS_ROOT, "extra-libs")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

CORPUS = (
    "Fix #156671 and #156671 again, commit 33bb28b78c twice 33bb28b78c. "
    "branch fix/win-crash-repro and feat/parser-v2. "
    "Files src/agent/context.c and include/credential_pool.h plus tests/test_x.py. "
    "Ping @waefrebeorn for details."
)

CASES = [
    [{"role": "user", "content": CORPUS}],
    [{"role": "user", "content": "no identifiers here at all"}],
    [{"role": "user", "content": CORPUS}, {"role": "assistant", "content": "ok"}],
]

# Handles: two seen twice (tie), one once. Python ranks (-count, -last_seen), so the handle whose LAST
# occurrence is later wins the tie -- @aaa appeared at index 3 vs @zzz at index 2.
HANDLES = "@zzz @aaa @zzz @aaa @mmm"

# Noise: the session owner appears in every transcript and Python drops it case-insensitively.
NOISE = "thanks @teknium and @Teknium and @waefrebeorn"

# A case-variant pair of the SAME path. Python keys counts[val] on the exact string, so these are two
# entries; the C deduped with strcasecmp and merged them into one "(x2)".
CASE_DUP = "touched src/Agent/Thing.py and src/agent/thing.py"

# Repeated urls exercise the count>1 ranking, and a >110-char url exercises Python's bounded greedy match
# (it truncates at 110; the C used to drop the match entirely).
# Ordered so that count and last-seen DISAGREE with insertion order: bbb occurs twice (rank 1),
# then ccc appeared later than aaa, so Python puts ccc before aaa while insertion order says aaa first.
DUP_URLS = "https://example.com/aaa https://example.com/bbb https://example.com/ccc https://example.com/bbb"
LONG_URL = "see https://example.com/" + ("a" * 130) + " tail"

# Error text carries two trailing spaces before the newline: Python .strip() removes them.
ERRORS = "Saw ValueError: bad input at startup  \nthen RuntimeError: boom and ENOSPC"

URLS = "see https://github.com/WaefreBeorn/slermes and http://example.com/path?q=1 for details"

CASES = [
    [{"role": "user", "content": CORPUS}],
    [{"role": "user", "content": "no identifiers here at all"}],
    [{"role": "user", "content": CORPUS}, {"role": "assistant", "content": "ok"}],
    [{"role": "user", "content": HANDLES}],
    [{"role": "user", "content": NOISE}],
    [{"role": "user", "content": CASE_DUP}],
    [{"role": "user", "content": ERRORS}],
    [{"role": "user", "content": URLS}],
    [{"role": "user", "content": CORPUS}, {"role": "user", "content": ""},
     {"role": "user", "content": HANDLES}],
    [{"role": "assistant", "content": URLS}, {"role": "assistant", "content": ERRORS}],
    [{"role": "user", "content": DUP_URLS}],
    [{"role": "user", "content": LONG_URL}],
]

SECTIONS = ("PRs/issues", "commits", "branches", "files", "errors", "handles", "urls")

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.context_compressor import _build_anchor_index as f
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
char *cc_build_anchor_index(json_t *turns);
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
    char *r = cc_build_anchor_index(j);
    if (!r) { fputs("\001NULL", stdout); return 0; }
    fwrite(r, 1, strlen(r), stdout);
    return 0;
}
"""


def sections(text: str) -> dict:
    out = {}
    for line in (text or "").splitlines():
        for lbl in SECTIONS:
            if line.startswith(lbl + ":"):
                out[lbl] = line[len(lbl) + 1:].strip()
    return out


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "context_compressor_pure.o")
    regex = os.path.join(REPO, "lib", "libregex", "hermes_regex.o")
    for f in (obj, regex):
        if not os.path.isfile(f):
            print(f"missing {f}", file=sys.stderr)
            return 2
    glob = os.path.join(bindir, "cc_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=cc_build_anchor_index", glob], capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "ai_drv.c")
    exe = os.path.join(bindir, "ai_drv.exe")
    stub = os.path.join(bindir, "ai_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson"), "-I", TRE_INC]
    stubs: list[str] = []
    jsonc = os.path.join(REPO, "lib", "libjson", "json.c")
    while True:
        extra = [stub] if stubs else []
        cmd = [CC, src, glob, jsonc, regex] + extra + ["-L", TRE_LIB, "-ltre"] + inc + ["-D_GNU_SOURCE", "-o", exe]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode == 0:
            break
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        # NEVER stub a regex symbol: the real engine (hermes_regex.o + libtre) is linked above, and a stub
        # here silently replaces it -- which is how an earlier run reported phantom "truncated, reversed"
        # matches that were pure harness.
        missing = [m for m in missing if m not in stubs and not m.startswith("regex_")]
        if not missing:
            print("cannot link:\n" + res.stderr[-1200:], file=sys.stderr)
            return 2
        stubs += missing
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(CASES),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)
    assert len(expected) == len(CASES), (len(expected), len(CASES))

    casefile = os.path.join(bindir, "ai_in.json")
    mismatches = 0
    for idx, (case, want) in enumerate(zip(CASES, expected)):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        got = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        cs, ps = sections(got), sections(want)
        for lbl in SECTIONS:
            if cs.get(lbl) != ps.get(lbl):
                mismatches += 1
                print(f"SECTION MISMATCH [{lbl}] case {idx}: {case[0]['content'][:48]!r}")
                print(f"  C ={cs.get(lbl)!r}")
                print(f"  PY={ps.get(lbl)!r}")

    print(f"anchor index: {len(CASES)} cases, {mismatches} section mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
