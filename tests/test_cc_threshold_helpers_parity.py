#!/usr/bin/env python3
"""Behavioural parity test: the two threshold helpers vs LIVE Python.

  cc_effective_threshold_percent  vs ContextCompressor._effective_threshold_percent
      Raise-only small-context floor: below 512K a model triggers at >= 75%, never below. The boundary
      matters -- 511999 must be raised, 512000 must NOT -- so the test walks the edges rather than a
      couple of round numbers.

  cc_apply_threshold_tokens_cap    vs _effective_threshold_cap + the caller's clamp
      Python: cap = min(configured_cap, context_length) when configured_cap > 0, else None;
              threshold = cap if cap is not None and cap < threshold else threshold.
      The C folds both steps into one function, so the test reproduces the Python pair verbatim and
      compares the final number -- including cap=0 and cap=1, where "configured at all" flips.

Both were CORRECT when measured; these are regression guards, not a fix. They read their expectations
from live Python, so a future wording or constant change shows up here instead of silently drifting.

Usage: python tests/test_cc_threshold_helpers_parity.py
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

PCT = [(cl, tp) for cl in (0, 1000, 64000, 511999, 512000, 512001, 1000000)
       for tp in (0.5, 0.6, 0.75, 0.8, 0.9)]
CAP = [(t, c, ctx) for t in (1000, 50000) for c in (0, 1, 40000, 100000) for ctx in (64000, 200000)]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.context_compressor import ContextCompressor as C
pct, cap = json.load(sys.stdin)
res = {"pct": [C._effective_threshold_percent(a, b) for a, b in pct], "cap": []}
for t, c, ctx in cap:
    x = C.__new__(C)
    x.threshold_tokens_cap = (c if c > 0 else None)
    x.threshold_tokens = t
    ec = x._effective_threshold_cap(ctx)
    res["cap"].append(ec if ec is not None and ec < t else t)
print(json.dumps(res))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
double cc_effective_threshold_percent(long context_length, double threshold_percent);
long cc_apply_threshold_tokens_cap(long threshold_tokens, long cap, long context_length);
int main(int argc, char **argv) {
    if (argc < 5) return 2;
    if (strcmp(argv[1], "pct") == 0)
        printf("%.17g", cc_effective_threshold_percent(atol(argv[2]), atof(argv[3])));
    else
        printf("%ld", cc_apply_threshold_tokens_cap(atol(argv[2]), atol(argv[3]), atol(argv[4])));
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
    for sym in ("cc_effective_threshold_percent", "cc_apply_threshold_tokens_cap"):
        r = subprocess.run([OBJCOPY, f"--globalize-symbol={sym}", glob], capture_output=True, text=True)
        if r.returncode != 0:
            print(r.stderr[-600:], file=sys.stderr)
            return 2
    src = os.path.join(bindir, "ep_drv.c")
    exe = os.path.join(bindir, "ep_drv.exe")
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

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps([PCT, CAP]),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    res = json.loads(py.stdout)

    mismatches = 0
    for (cl, tp), want in zip(PCT, res["pct"]):
        out = subprocess.run([exe, "pct", str(cl), str(tp), "0"], capture_output=True).stdout.decode().strip()
        if not out:
            mismatches += 1; print(f"PCT EMPTY cl={cl} tp={tp}"); continue
        got = float(out)
        if abs(got - want) > 1e-12:
            mismatches += 1
            print(f"PCT MISMATCH cl={cl} tp={tp}: C={got} PY={want}")
    for (t, c, ctx), want in zip(CAP, res["cap"]):
        out = subprocess.run([exe, "cap", str(t), str(c), str(ctx)], capture_output=True).stdout.decode().strip()
        if not out:
            mismatches += 1; print(f"CAP EMPTY t={t} cap={c} ctx={ctx}"); continue
        got = int(out)
        if got != want:
            mismatches += 1
            print(f"CAP MISMATCH t={t} cap={c} ctx={ctx}: C={got} PY={want}")

    total = len(PCT) + len(CAP)
    print(f"threshold helpers parity: {total} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
