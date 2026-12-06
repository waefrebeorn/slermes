#!/usr/bin/env python3
"""Parity: antr_extract_preserved_thinking_blocks vs LIVE Python.

Stage 2 of the native-Anthropic accounting chain. This is the FALLBACK carrier: when no ordered
anthropic_content_blocks survive sanitisation, assistant_replay_carrier falls back to the thinking blocks kept in
`reasoning_details`, and those are what native_anthropic_row_costs prices.

Two rules, both with cases:
  * only blocks whose `type` normalises (strip + lower) to "thinking" or "redacted_thinking" are kept, in their
    ORIGINAL order;
  * a turn stamped by a NON-Claude Converse model keeps NONE of them -- Claude rejects another family's sealed
    blobs ("Invalid `data` in `redacted_thinking` block") and no Anthropic route signed them. Unstamped turns
    keep theirs.

The comparison is on the serialised block list, so order, dropped fields and the deep copy all show up.

Usage: python tests/test_anthropic_extract_thinking_parity.py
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
    # thinking + redacted_thinking kept in order, a text block dropped
    {"role": "assistant", "reasoning_details": [
        {"type": "thinking", "thinking": "a"},
        {"type": "text", "text": "not a carrier"},
        {"type": "redacted_thinking", "data": "zz"}]},
    # NORMALISATION: surrounding whitespace and case still count as a thinking block
    {"role": "assistant", "reasoning_details": [{"type": "  Thinking\n", "thinking": "a"}]},
    # ... and a lookalike that is NOT one of the two types
    {"role": "assistant", "reasoning_details": [{"type": "thinking_summary", "thinking": "a"}]},
    # no reasoning_details at all
    {"role": "assistant", "content": "plain"},
    # reasoning_details not a list
    {"role": "assistant", "reasoning_details": {"type": "thinking"}},
    # non-dict entries inside the list are skipped
    {"role": "assistant", "reasoning_details": [42, {"type": "thinking", "thinking": "a"}]},
    # FOREIGN issuer: a non-Claude model stamped this turn -> nothing survives
    {"role": "assistant", "reasoning_details": [
        {"type": "bedrock.native_assistant", "model": "anthropic.claude-3-5-sonnet"},
        {"type": "thinking", "thinking": "a"}]},
    # foreign issuer really foreign (not claude) -> blocked
    {"role": "assistant", "reasoning_details": [
        {"type": "bedrock.native_assistant", "model": "amazon.nova-pro-v1:0"},
        {"type": "thinking", "thinking": "a"}]},
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.anthropic_message_convert import _extract_preserved_thinking_blocks as f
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
json_t *antr_extract_preserved_thinking_blocks(const json_t *m);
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
    json_t *m = json_parse(in, NULL);
    json_t *blocks = antr_extract_preserved_thinking_blocks(m);
    if (!blocks) { fputs("\001NULL", stdout); return 0; }
    char *s = json_serialize(blocks);
    if (s) { fputs(s, stdout); free(s); }
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "anthropic_message_convert.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "ext_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=antr_extract_preserved_thinking_blocks", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "ext_drv.c")
    exe = os.path.join(bindir, "ext_drv.exe")
    stub = os.path.join(bindir, "ext_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson")]
    stubs: list[str] = []
    jsonc = os.path.join(REPO, "lib", "libjson", "json.c")
    while True:
        extra = [stub] if stubs else []
        cmd = [CC, src, glob, jsonc] + extra + inc + ["-D_GNU_SOURCE", "-o", exe]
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

    casefile = os.path.join(bindir, "ext_in.json")
    mismatches = 0
    empty = 0
    for idx, (case, want) in enumerate(zip(CASES, expected)):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        out = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace").strip()
        try:
            got = json.loads(out) if out else None
        except json.JSONDecodeError:
            got = out
        if not want:
            empty += 1
        if got != want:
            mismatches += 1
            print(f"MISMATCH case {idx}: C={got} PY={want}")

    print(f"preserved-thinking parity: {len(CASES)} cases, {mismatches} mismatches "
          f"({empty} case(s) expect an EMPTY list)")
    if empty == 0 or empty == len(CASES):
        print("  the corpus must contain both kept and dropped cases -- fix the fixtures")
        return 1
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
