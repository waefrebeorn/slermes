#!/usr/bin/env python3
"""Behavioural parity + discrimination test: cc_compute_threshold_tokens vs LIVE Python.

Python's rule (agent/context_compressor.py::_compute_threshold_tokens), after the floor:

    trigger_cap = int(effective_window * 0.85)
    if effective_window > 0 and floored > pct_value and floored > trigger_cap:
        floored = max(pct_value, trigger_cap)
    if effective_window > 0 and floored >= effective_window:
        return max(1, min(trigger_cap, effective_window - 1))
    return floored

The C had the second rule but NOT the first. The first is what stops the minimum-context floor from
eating the provider's output reservation: without it, a window in the ~64K-90K band returns the floor
where Python returns 85% of the effective budget, so auto-compaction triggers far later than intended --
and on providers that silently clip over-window prompts, the overflow backstop never fires and the
session wedges (#14690).

The test asserts two things:
  1. C == live Python on every case (0 mismatches);
  2. some cases actually DISCRIMINATE -- it recomputes what the old logic (no trigger_cap clamp) would
     have returned and reports how many cases it gets wrong. If that count is 0, the test proves nothing
     about the fix and says so.

Usage: python tests/test_cc_threshold_tokens_parity.py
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

GRID = [(cl, tp, mt)
        for cl in (64000, 66000, 68000, 70000, 72000, 75000, 80000, 90000, 128000, 200000, 1000000)
        for tp in (0.5, 0.6, 0.75, 0.85, 0.9, 1.0)
        for mt in (0, 2048, 8192, 65536)]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
import agent.context_compressor as m
C = m.ContextCompressor
MINL = m.MINIMUM_CONTEXT_LENGTH
grid = json.load(sys.stdin)

def old_logic(cl, tp, mt):
    """What the previous C returned: no trigger_cap clamp."""
    w = cl - (mt or 0)
    if w <= 0:
        w = cl
    pct = int(w * tp)
    fl = max(pct, MINL)
    if w > 0 and fl >= w:
        r = int(w * 0.85)
        r = min(r, w - 1)
        return max(r, 1)
    return fl

print(json.dumps({
    "new": [int(C._compute_threshold_tokens(a, b, (c or None))) for a, b, c in grid],
    "old": [old_logic(a, b, c) for a, b, c in grid],
}))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
void *regex_compile(void) { return 0; }  void *regex_findall(void) { return 0; }
void *regex_search(void) { return 0; }   void regex_free(void) {}
void regex_match_free(void) {}           void *arh_tool_call_id_variants(void) { return 0; }
void *hermes_redact_force(void) { return 0; }
void *cc_strip_image_parts_from_parts(void) { return 0; }
void *context_compressor__extract_pruned_skill_names(void) { return 0; }
void *context_compressor_content_text(void) { return 0; }
void *estimate_messages_tokens_rough(void) { return 0; }
void *get_model_context_length(void) { return 0; }
long cc_compute_threshold_tokens(long context_length, double threshold_percent, long max_tokens);
int main(int argc, char **argv) {
    if (argc < 4) return 2;
    printf("%ld", cc_compute_threshold_tokens(atol(argv[1]), atof(argv[2]), atol(argv[3])));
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
    r = subprocess.run([OBJCOPY, "--globalize-symbol=cc_compute_threshold_tokens", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "ctt_drv.c")
    exe = os.path.join(bindir, "ctt_drv.exe")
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

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(GRID), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    res = json.loads(py.stdout)

    mismatches = 0
    discriminates = 0
    for (cl, tp, mt), want, old in zip(GRID, res["new"], res["old"]):
        got = int(subprocess.run([exe, str(cl), str(tp), str(mt)],
                                 capture_output=True).stdout.decode().strip())
        if got != want:
            mismatches += 1
            if mismatches <= 10:
                print(f"MISMATCH cl={cl} tp={tp} mt={mt}: C={got} PY={want}")
        if old != want:
            discriminates += 1

    print(f"cc_compute_threshold_tokens parity: {len(GRID)} cases, {mismatches} mismatches")
    print(f"  cases where the OLD (no trigger_cap clamp) logic differs: {discriminates}")
    if discriminates == 0:
        print("  WARNING: no case distinguishes the fix from the old logic -- the suite proves nothing")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
