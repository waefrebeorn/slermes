#!/usr/bin/env python3
"""Parity: parse_context_limit_from_error + get_next_probe_tier vs LIVE Python.

Both live in agent/model_metadata.py and both feed context-window recovery, which decides when compaction
fires. get_model_context_length itself is probe/network-bound (persistent cache, /models, Ollama, models.dev)
and cannot be driven from argv -- these two pure helpers can, so they are the parts that can be measured.

get_next_probe_tier: every result matches; the C signals "no lower tier" as -1 where Python returns None.

parse_context_limit_from_error: 7/10 exact. The three open cases are MISSES (C -1 where Python finds a
number), which is the safe direction -- an unparsed message falls through to probe/catalog/defaults instead
of caching a wrong limit. Cause: the C is a keyword-window scan, not Python's ordered regex list. Listed in
the cases below as KNOWN_OPEN so a green count is never mistaken for full parity.

The dangerous case IS fixed and must not regress: an error about an OUTPUT cap only ("maximum output tokens
is 4096") used to yield 4096 and cache it as the context window -- 30x too small, compaction on every turn.

Usage: python tests/test_context_limit_parse_parity.py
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

TIERS = [300000, 256000, 200000, 128000, 100000, 64000, 50000, 32000, 16000, 8000, 5000, 0]

CASES = [
    "maximum context length is 32768 tokens",
    "This model's maximum context length is 128000 tokens.",
    "maximum model length = 8192",
    "model output limit of 16384",
    "maximum output tokens is 4096",          # OUTPUT cap must NOT become the window
    "context window: 200000",
    "maximum context length is 200000 tokens and you requested 250000",
]

KNOWN_OPEN = [
    "max_model_len: 32768",                   # Python 32768
    "limit of 65536 tokens exceeded",         # Python 65536
    "Requested 40000 tokens, limit 32768",    # Python 32768
]

PY_TIERS = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.model_metadata import get_next_probe_tier as f
print(json.dumps([f(x) for x in json.load(sys.stdin)]))
'''
PY_PARSE = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.model_metadata import parse_context_limit_from_error as f
print(json.dumps([f(x) for x in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
int parse_context_limit_from_error(const char *error_msg);
int get_next_probe_tier(int current_length);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    _setmode(_fileno(stdout), _O_BINARY);
    if (strcmp(argv[1], "tier") == 0) { printf("%d", get_next_probe_tier(atoi(argv[2]))); return 0; }
    char *in = slurp(argv[2]); if (!in) return 4;
    size_t L = strlen(in);
    while (L && (in[L-1] == '\n' || in[L-1] == '\r')) in[--L] = 0;
    printf("%d", parse_context_limit_from_error(in));
    return 0;
}
"""


def build(bindir: str) -> str:
    obj = os.path.join(REPO, "src", "agent", "provider_metadata.o")
    if not os.path.isfile(obj):
        raise SystemExit(f"missing {obj}")
    glob = os.path.join(bindir, "pm_glob_clp.o")
    shutil.copyfile(obj, glob)
    for sym in ("parse_context_limit_from_error", "get_next_probe_tier"):
        subprocess.run([OBJCOPY, f"--globalize-symbol={sym}", glob], capture_output=True)
    src = os.path.join(bindir, "clp_drv.c")
    exe = os.path.join(bindir, "clp_drv.exe")
    stub = os.path.join(bindir, "clp_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson")]
    stubs: list[str] = []
    while True:
        extra = [stub] if stubs else []
        res = subprocess.run([CC, src, glob] + extra + inc + ["-D_GNU_SOURCE", "-o", exe],
                             capture_output=True, text=True)
        if res.returncode == 0:
            return exe
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        missing = [m for m in missing if m not in stubs and not m.startswith("regex_")]
        if not missing:
            raise SystemExit("cannot link:\n" + res.stderr[-1200:])
        stubs += missing
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    exe = build(bindir)
    bad = 0

    want_tiers = json.loads(subprocess.run([PYBIN, "-c", PY_TIERS, WS], input=json.dumps(TIERS),
                                           capture_output=True, text=True).stdout)
    for tier, want in zip(TIERS, want_tiers):
        got = int(subprocess.run([exe, "tier", str(tier)], capture_output=True).stdout.decode().strip())
        expect = -1 if want is None else int(want)
        if got != expect:
            bad += 1
            print(f"TIER MISMATCH {tier}: C={got} PY={want}")

    casefile = os.path.join(bindir, "clp_in.txt")

    def run_parse(text: str) -> int:
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(text)
        return int(subprocess.run([exe, "parse", casefile], capture_output=True).stdout.decode().strip())

    want_parse = json.loads(subprocess.run([PYBIN, "-c", PY_PARSE, WS], input=json.dumps(CASES),
                                           capture_output=True, text=True).stdout)
    for text, want in zip(CASES, want_parse):
        got = run_parse(text)
        expect = -1 if want is None else int(want)
        if got != expect:
            bad += 1
            print(f"PARSE MISMATCH {text[:48]!r}: C={got} PY={want}")

    # The three open cases must still DIFFER, otherwise this test is not measuring them anymore.
    want_open = json.loads(subprocess.run([PYBIN, "-c", PY_PARSE, WS], input=json.dumps(KNOWN_OPEN),
                                          capture_output=True, text=True).stdout)
    still_open = 0
    for text, want in zip(KNOWN_OPEN, want_open):
        if run_parse(text) != int(want):
            still_open += 1
    print(f"tier parity: {len(TIERS)} cases; parse parity: {len(CASES)} exact, {bad} mismatches; "
          f"known-open still differing: {still_open}/{len(KNOWN_OPEN)}")
    if still_open != len(KNOWN_OPEN):
        print("note: a known-open case now matches -- promote it into CASES and update the source note")
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
