#!/usr/bin/env python3
"""Parity: estimate_tokens_rough_text vs LIVE Python model_metadata.estimate_tokens_rough.

Python's rule is NOT "chars/4 for everything":
  * all-ASCII  -> ceil(chars / 4)
  * otherwise  -> one token per CJK/Hangul/Kana code point, PLUS ceil(UTF-8 bytes of the rest / 4)

The byte-counting half is a deliberate correction, not a detail: Cyrillic/Greek/Arabic are 2 bytes per
character, so counting characters under-estimates them about 2x, and a session rides the provider ceiling
below the compaction threshold with the preflight check staying quiet. Python's own docstring records that
calibration (Russian 0.67 -> 1.24, Arabic 0.53 -> 0.96, Hindi 0.34 -> 0.90, Greek 0.37 -> 0.68).

This function is the building block the MESSAGE-level estimate needs. estimate_messages_tokens_rough still
sums content fields over ceil(chars/4) and is documented in-source as a known gap (Python estimates over
str(_wire_message_shadow(msg)) -- the dict repr). Porting the repr is the remaining work; this piece is done
and proven so that step has a correct foundation instead of a second guess.

Usage: python tests/test_estimate_tokens_rough_parity.py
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
    "",
    "a",
    "hello world",
    "abcd",
    "\u041f\u0440\u0438\u0432\u0435\u0442 \u043c\u0438\u0440",          # Russian: 2 bytes/char
    "\u0645\u0631\u062d\u0628\u0627 \u0628\u0627\u0644\u0639\u0627\u0644\u0645",  # Arabic
    "\u65e5\u672c\u8a9e\u306e\u30c6\u30ad\u30b9\u30c8",                  # Japanese: dense
    "\ud55c\uad6d\uc5b4 \ud14d\uc2a4\ud2b8",                              # Korean: dense
    "mixed ASCII and \u65e5\u672c\u8a9e text",
    "caf\u00e9 r\u00e9sum\u00e9",                                        # accented Latin
    "\U0001f600 emoji test",
    "x" * 1000,
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.model_metadata import estimate_tokens_rough as f
print(json.dumps([f(c) for c in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
int estimate_tokens_rough_text(const char *text);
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
    size_t L = strlen(in);
    while (L && (in[L-1] == '\n' || in[L-1] == '\r')) in[--L] = 0;
    printf("%d", estimate_tokens_rough_text(in));
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "provider_metadata.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/agent/provider_metadata.c first", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "pm_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=estimate_tokens_rough_text", glob], capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "etr_drv.c")
    exe = os.path.join(bindir, "etr_drv.exe")
    stub = os.path.join(bindir, "etr_stubs.c")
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
    expected = json.loads(py.stdout)

    casefile = os.path.join(bindir, "etr_in.txt")
    mismatches = 0
    for case, want in zip(CASES, expected):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(case)
        out = subprocess.run([exe, casefile], capture_output=True).stdout.decode().strip()
        if not out:
            mismatches += 1; print(f"EMPTY OUTPUT for {case[:24]!r}"); continue
        got = int(out)
        if got != want:
            mismatches += 1
            print(f"MISMATCH {case[:26]!r}: C={got} PY={want}")

    print(f"estimate_tokens_rough_text parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
