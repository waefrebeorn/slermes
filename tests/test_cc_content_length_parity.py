#!/usr/bin/env python3
"""Behavioural parity test: cc_content_length_for_budget vs LIVE Python _content_length_for_budget.

Two defects found by measuring, both in the budget path that decides when compaction fires:

  1. IMAGE PRICE WAS A STALE CONSTANT. Python charges current_image_token_cost() * _CHARS_PER_TOKEN -- a
     LEARNED per-image price. The C used CC_IMAGE_CHAR_EQUIVALENT = 6400 while the live product is
     1500 * 4 = 6000, so every image over-counted its budget by 400 characters and compaction triggered
     earlier than Python intends. The gap would have widened as learning updated the cost. Now the C calls
     the ported accessor (same DEFAULT_COST 1500 as Python) and multiplies by CC_CHARS_PER_TOKEN.
  2. JSON NULL COST 4 CHARACTERS. Python does len(str(raw_content or "")) -> "" -> 0; the C serialized
     null to "null" and charged 4.

KNOWN LIMITATION, asserted in reverse at the bottom: for content that is neither a string nor a list,
Python measures the REPR ({"a": 1} -> 8 chars, single quotes and ", " separators) and the C measures
compact JSON (7). Message content is always a string or a parts list, so this path is not exercised in
practice; the test reports it as an expected difference rather than pretending parity.

Usage: python tests/test_cc_content_length_parity.py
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

SUPPORTED = [
    "hello",
    "",
    [{"type": "text", "text": "abc"}],
    [{"type": "image_url", "image_url": {"url": "x"}}],
    [{"type": "text", "text": "abc"}, {"type": "input_image"}],
    [{"type": "image"}],
    [{"type": "text", "text": ""}],
    ["raw string part"],
    [{"type": "text", "text": "a"}, {"type": "image"}],
    [{"type": "image"}, {"type": "image"}],
    123,
    True,
    None,
    [{"no_type": "z"}],
]

# Python repr vs compact JSON: expected to DIFFER. Asserted so the divergence is tracked, not forgotten.
KNOWN_DIVERGENT = [{"a": 1}]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.context_compressor import _content_length_for_budget as f
print(json.dumps([f(c) for c in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_json.h"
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
int cc_content_length_for_budget(const json_t *raw_content);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *j = json_parse(in, NULL);
    printf("%d", cc_content_length_for_budget(j));
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "context_compressor_pure.o")
    imgobj = os.path.join(REPO, "src", "agent", "image_token_cost.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/agent/context_compressor_pure.c first", file=sys.stderr)
        return 2
    if not os.path.isfile(imgobj):
        print(f"missing {imgobj}; compile src/agent/image_token_cost.c first", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "cc_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=cc_content_length_for_budget", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "clb_drv.c")
    exe = os.path.join(bindir, "clb_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    b = subprocess.run([CC, src, glob, os.path.join(REPO, "lib", "libjson", "json.c"), imgobj,
                        "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
                        "-I", os.path.join(REPO, "lib", "libjson"), "-D_GNU_SOURCE", "-o", exe],
                       capture_output=True, text=True)
    if b.returncode != 0:
        print(b.stderr[-1200:], file=sys.stderr)
        return 2

    cases = SUPPORTED + KNOWN_DIVERGENT
    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(cases), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    casefile = os.path.join(bindir, "clb_in.json")
    mismatches = 0
    for case, want in zip(SUPPORTED, expected[:len(SUPPORTED)]):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        out = subprocess.run([exe, casefile], capture_output=True).stdout.decode().strip()
        if not out:
            mismatches += 1; print(f"EMPTY OUTPUT for {str(case)[:50]}"); continue
        got = int(out)
        if got != want:
            mismatches += 1
            print(f"MISMATCH in={str(case)[:46]} C={got} PY={want}")

    # the documented divergence must still BE a divergence, or the note is stale
    stale = 0
    for case, want in zip(KNOWN_DIVERGENT, expected[len(SUPPORTED):]):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        got = int(subprocess.run([exe, casefile], capture_output=True).stdout.decode().strip())
        if got == want:
            stale += 1
            print(f"NOTE STALE: {case} now matches Python ({got}); the documented divergence no longer exists")

    print(f"cc_content_length_for_budget parity: {len(SUPPORTED)} supported cases, {mismatches} mismatches")
    print(f"  known-divergent cases that still differ: {len(KNOWN_DIVERGENT) - stale}/{len(KNOWN_DIVERGENT)}")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
