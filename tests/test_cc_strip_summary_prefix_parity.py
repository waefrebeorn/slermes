#!/usr/bin/env python3
"""Behavioural parity test: context-compression summary prefix stripping vs LIVE Python.

Python (agent/context_compressor.py::_strip_summary_prefix) strips the CURRENT summary prefix, any
LEGACY prefix, and every HISTORICAL prefix, then truncates at the end marker. Its prefix list is a
moving target: when the summary wording changes, the old wording is pushed into HISTORICAL.

The C had drifted in TWO ways at once:
  * its "current" prefix was 1,527 characters where Python's live one is 1,954 -- it was missing a
    whole sentence, so `startswith` failed and the CURRENT prefix was never stripped at all;
  * its HISTORICAL list held Python's slots 1..4, missing slot 0 (the 1,527-character one that the C
    was still calling "current"), and the array only had four slots.
Net effect: every compacted summary was re-injected into the next prompt with its entire prefix intact,
which is precisely the text the function exists to remove.

The test reads the constants out of the live Python module rather than hard-coding them, so it keeps
testing the CURRENT wording instead of yesterday's.

Usage: python tests/test_cc_strip_summary_prefix_parity.py
"""
from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
OBJCOPY = os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "objcopy.exe")
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

CONSTS = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
import agent.context_compressor as m
print(json.dumps({"P": m.SUMMARY_PREFIX, "L": m.LEGACY_SUMMARY_PREFIX,
                  "D": m._MERGED_SUMMARY_DELIMITER, "M": m._SUMMARY_END_MARKER,
                  "H": list(m._HISTORICAL_SUMMARY_PREFIXES)}))
'''

PY_FN = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.context_compressor import ContextCompressor as C
fn = getattr(C, "_strip_summary_prefix")
print(json.dumps([fn(c) for c in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
/* stubs: this object also contains the rest of the compressor, none of it on the tested path */
void *regex_compile(void) { return 0; }
void *regex_findall(void) { return 0; }
void *regex_search(void) { return 0; }
void regex_free(void) {}
void regex_match_free(void) {}
void *arh_tool_call_id_variants(void) { return 0; }
void *hermes_redact_force(void) { return 0; }
void *cc_strip_image_parts_from_parts(void) { return 0; }
void *context_compressor__extract_pruned_skill_names(void) { return 0; }
void *context_compressor_content_text(void) { return 0; }
void *estimate_messages_tokens_rough(void) { return 0; }
void *get_model_context_length(void) { return 0; }
char *cc_strip_summary_prefix(const char *summary);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    char *in = slurp(argv[1]);
    char *r = cc_strip_summary_prefix(in);
    if (!r) { printf("\001NULL"); return 0; }
    fwrite(r, 1, strlen(r), stdout);
    free(r); free(in);
    return 0;
}
"""


def build_cases(k: dict) -> list[str]:
    P, L, D, M, H = k["P"], k["L"], k["D"], k["M"], k["H"]
    cases = [
        "plain summary",
        "  padded body  ",
        P + " body after prefix",          # the CURRENT prefix: the one that never stripped
        L + " legacy body",
        "junk " + D + " kept tail",
        P + " body" + M + " tail after marker",
        M + " only marker",
        "",
        "   ",
        P + "  double spaced  ",
        D + "tail no prefix",
        P,
        P + " " + D + " both",
    ]
    cases += [h + " historical body" for h in H]   # every historical prefix, including the newest
    return cases


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "context_compressor_pure.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/agent/context_compressor_pure.c first", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "cc_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=cc_strip_summary_prefix", glob], capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "ccsp_drv.c")
    exe = os.path.join(bindir, "ccsp_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    b = subprocess.run([CC, src, glob, os.path.join(REPO, "lib", "libjson", "json.c"),
                        # context_compressor_pure.o calls w8_imagetoken_c457d3_current(); this test
                        # linked NEITHER the real object nor a stub, so it failed to link and had
                        # never run. Link the real object rather than stubbing the symbol.
                        os.path.join(REPO, "src", "agent", "image_token_cost.c"),
                        "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
                        "-I", os.path.join(REPO, "lib", "libjson"), "-D_GNU_SOURCE", "-o", exe],
                       capture_output=True, text=True)
    if b.returncode != 0:
        print(b.stderr[-1200:], file=sys.stderr)
        return 2

    k = json.loads(subprocess.run([PYBIN, "-c", CONSTS, WS], capture_output=True, text=True).stdout)
    cases = build_cases(k)
    py = subprocess.run([PYBIN, "-c", PY_FN, WS], input=json.dumps(cases), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    casefile = os.path.join(bindir, "ccsp_in.txt")
    mismatches = 0
    for case, want in zip(cases, expected):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(case)
        raw = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        got = None if raw.startswith("\x01NULL") else raw
        if got != want:
            mismatches += 1
            print(f"MISMATCH in={case[:50]!r}\n  C ={str(got)[:100]!r}\n  PY={want[:100]!r}")
    print(f"cc_strip_summary_prefix parity: {len(cases)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
