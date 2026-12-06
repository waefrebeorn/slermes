#!/usr/bin/env python3
"""Parity: antr_assistant_replay_carrier vs LIVE Python assistant_replay_carrier.

This is the piece that decides WHICH carrier replays an assistant turn, and both branches are security-relevant:

  * the ORDERED sidecar (anthropic_content_blocks) wins when any block survives sanitisation;
  * otherwise the thinking blocks kept in reasoning_details.

Inside the ordered path, tool_use `input` is re-sourced from `tool_calls` -- redacted at storage time -- instead of
from the captured block, which is the RAW API response. A secret the model inlined into a tool call must therefore
never reappear on the wire, and case 1 asserts exactly that by putting a different value in each place.

Also pinned: blank text blocks are dropped (their cache_control is RELOCATED, not lost), a turn with nothing
cacheable gets a "(empty)" placeholder so it stays schema-valid, unknown block types are dropped, and
cache_control written INTO content is carried over.

Usage: python tests/test_anthropic_replay_carrier_parity.py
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

CC_MARK = {"type": "ephemeral"}

CASES = [
    # 1. ordered wins; tool_use input comes from the REDACTED tool_calls, not the captured block
    {"role": "assistant", "content": "x",
     "tool_calls": [{"id": "call_1", "function": {"name": "run", "arguments": "{\"cmd\":\"***\"}"}}],
     "anthropic_content_blocks": [
         {"type": "thinking", "thinking": "t", "signature": "sig-1"},
         {"type": "tool_use", "id": "call_1", "name": "run", "input": {"cmd": "REAL-SECRET"}}]},
    # 2. blank text is dropped and its cache_control is RELOCATED onto the surviving thinking block
    {"role": "assistant",
     "anthropic_content_blocks": [
         {"type": "text", "text": "   ", "cache_control": CC_MARK},
         {"type": "thinking", "thinking": "t", "signature": "s"}]},
    # 3. nothing cacheable survives but a blank text + cc existed -> "(empty)" placeholder carries the marker
    {"role": "assistant",
     "anthropic_content_blocks": [{"type": "text", "text": "", "cache_control": CC_MARK}]},
    # 4. unknown block type is dropped; a surviving text block keeps its order
    {"role": "assistant",
     "anthropic_content_blocks": [{"type": "mystery", "x": 1}, {"type": "text", "text": "hello"}]},
    # 5. no ordered sidecar -> fall back to reasoning_details
    {"role": "assistant", "reasoning_details": [{"type": "thinking", "thinking": "r"}]},
    # 6. ordered sidecar present but NOTHING survives -> fall back
    {"role": "assistant", "reasoning_details": [{"type": "thinking", "thinking": "r"}],
     "anthropic_content_blocks": [{"type": "mystery"}]},
    # 7. cache_control written INTO content is carried onto the last cacheable block
    {"role": "assistant",
     "content": [{"type": "text", "text": "body", "cache_control": CC_MARK}],
     "anthropic_content_blocks": [{"type": "text", "text": "a"}, {"type": "text", "text": "b"}]},
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.anthropic_message_convert import assistant_replay_carrier as f
out = []
for m in json.load(sys.stdin):
    ordered, blocks = f(m)
    out.append([bool(ordered), blocks])
print(json.dumps(out))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
int antr_assistant_replay_carrier(const json_t *m, json_t **out_blocks);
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
    json_t *blocks = NULL;
    int ordered = antr_assistant_replay_carrier(m, &blocks);
    char *bs = blocks ? json_serialize(blocks) : NULL;
    printf("[%s, %s]", ordered ? "true" : "false", bs ? bs : "[]");
    if (bs) free(bs);
    if (blocks) json_free(blocks);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "anthropic_message_convert.o")
    adapter = os.path.join(REPO, "src", "agent", "anthropic_adapter_ports.o")
    for f in (obj, adapter):
        if not os.path.isfile(f):
            print(f"missing {f}", file=sys.stderr)
            return 2
    glob = os.path.join(bindir, "rc_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=antr_assistant_replay_carrier", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "rc_drv.c")
    exe = os.path.join(bindir, "rc_drv.exe")
    stub = os.path.join(bindir, "rc_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson")]
    stubs: list[str] = []
    jsonc = os.path.join(REPO, "lib", "libjson", "json.c")
    while True:
        extra = [stub] if stubs else []
        # The REAL sanitizer object: antr_sanitize_tool_id lives there, and stubbing it (as the auto-stub
        # loop did) makes every id comparison fail, so the redacted tool_calls input is never substituted and
        # the captured RAW input leaks into the replay payload. A stub written to satisfy the linker deleted
        # the function under test's collaborator.
        cmd = [CC, src, glob, jsonc, adapter] + extra + inc + ["-D_GNU_SOURCE", "-o", exe]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode == 0:
            break
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        # NEVER stub the collaborator under measurement either: only regex_* and antr_* are excluded, and a
        # symbol that survives here is a genuine missing dependency to link, not a stub candidate.
        missing = [m for m in missing
                   if m not in stubs and not m.startswith("regex_") and not m.startswith("antr_")]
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

    casefile = os.path.join(bindir, "rc_in.json")
    mismatches = 0
    for idx, (case, want) in enumerate(zip(CASES, expected)):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        out = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace").strip()
        try:
            got = json.loads(out) if out else None
        except json.JSONDecodeError:
            got = out
        if got != want:
            mismatches += 1
            print(f"MISMATCH case {idx}:\n  C ={json.dumps(got)[:300]}\n  PY={json.dumps(want)[:300]}")

    # the security property, stated as its own assertion rather than inferred from the diff
    leak = 0
    with open(casefile, "w", encoding="utf-8", newline="") as fh:
        fh.write(json.dumps(CASES[0]))
    out0 = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
    if "REAL-SECRET" in out0:
        leak += 1
        print("SECRET LEAK: the captured block's tool_use input reached the replay payload")
    if not expected[0][0]:
        print("NOTE: case 1 did not take the ordered path in Python -- the leak check proves nothing")

    ordered_cases = sum(1 for w in expected if w[0])
    print(f"replay carrier parity: {len(CASES)} cases, {mismatches} mismatches, {leak} leak(s); "
          f"{ordered_cases} case(s) take the ordered path")
    if ordered_cases == 0 or ordered_cases == len(expected):
        print("  the corpus must exercise BOTH carriers -- fix the fixtures")
        return 1
    return 1 if (mismatches or leak) else 0


if __name__ == "__main__":
    raise SystemExit(main())
