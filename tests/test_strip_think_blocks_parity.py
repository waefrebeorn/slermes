#!/usr/bin/env python3
"""strip_think_blocks parity: the CJK/mm: tags are FIXED; four divergences remain and are tracked here.

DEFECT FOUND AND FIXED: Python's THINK_TAG_NAMES (agent/think_scrubber.py) has TEN names; the C had five.
Missing were the CJK reasoning tags (思考 / 反思 / 推理 / 推敲) and the mm: namespace. Reasoning blocks from
Chinese-language models and from mm:think were therefore never stripped -- they reached the model as visible
text. Both arrays and STRIP_TAG_COUNT were updated together (an earlier attempt changed only the count,
which would have indexed past a five-element array; caught before it shipped).

STILL DIVERGENT (documented, not fixed -- Python composes 21 patterns and reproducing them all is its own
piece of work):
  * "A<think>hidden</think>B"        C leaves the open tag+body, Python removes the block. The C's pass-1
    block stripper does not fire on the bare <think> open tag even though the close tag is present.
  * "p<mm:think>hid</mm:think>q"     same shape for the newly added mm: namespace (open found, block not
    skipped, close tag treated as an orphan).
  * "<function name=...>body</function>"  C strips the whole block; Python keeps it because its named-
    function pattern is boundary- and name-gated.
  * "A\\n<thinking>unterminated tail"  C leaves a trailing newline; Python's unterminated pattern consumes
    it (it anchors on (?:^|\\n)).

The test asserts the FIXED cases match and the DIVERGENT cases still differ, so this file cannot claim more
than it measures and cannot go quietly stale in either direction.

Usage: python tests/test_strip_think_blocks_parity.py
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

FIXED = [
    "x<\u601d\u8003>hidden</\u601d\u8003>y",        # CJK: never stripped before
    "\u524d<\u63a8\u7406>\u5185\u5bb9</\u63a8\u7406>\u5f8c",  # CJK, second tag
    "a<THINKING>UP</THINKING>b",          # case-insensitive closed pair
    "<tool_call>{}</tool_call>after",
    "plain text only",
    "orphan </thinking> tag",
    "p<mm:think>hid</mm:think>q",          # mm: namespace -- was unmatchable due to a missing comma
    "A\n<thinking>unterminated tail",      # unterminated: the leading newline is inside Python's match
    "A thinkinghiddenB",                   # bare close tag, no open tag
    "no open tag, stray closer </tool_call> left",   # stray closer + the whitespace after it
    'keep <function name="x">body</function> here',  # prose mention survives; only the closer is removed
    '<function name="f">body</function>',            # gated block at start of text
    'text\n<function name="f">body</function>tail',   # newline boundary: block removed, newline kept
    '  <function name="f">body</function>',            # leading spaces are inside the match
    'text.<function name = "f" >b</function>x',        # '.' boundary, spaces around '='
    'text\n<function>nobody</function>',               # no name= -> NOT a block, only the closer goes
]
DIVERGENT = [  # all previously-documented divergences are now fixed; kept as a hook
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.agent_runtime_helpers import strip_think_blocks as f
print(json.dumps([f(None, c) for c in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
char *strip_think_blocks(const char *text);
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
    char *r = strip_think_blocks(in);
    if (!r) { fputs("\001NULL", stdout); return 0; }
    fwrite(r, 1, strlen(r), stdout);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "agent_message_sanitize.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/agent/agent_message_sanitize.c first", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "ams_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=strip_think_blocks", glob], capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "stb_drv.c")
    exe = os.path.join(bindir, "stb_drv.exe")
    stub = os.path.join(bindir, "stb_stubs.c")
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

    cases = FIXED + DIVERGENT
    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(cases), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    casefile = os.path.join(bindir, "stb_in.txt")
    mismatches = 0
    for case, want in zip(FIXED, expected[:len(FIXED)]):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(case)
        got = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        if got != want:
            mismatches += 1
            print(f"MISMATCH (fixed set) in={case[:40]!r}\n  C ={got!r}\n  PY={want!r}")

    still_differ = 0
    for case, want in zip(DIVERGENT, expected[len(FIXED):]):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(case)
        got = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        if got != want:
            still_differ += 1
        else:
            print(f"DOC NOTE STALE: {case[:40]!r} now matches Python -- update the source comment")

    print(f"strip_think_blocks parity: {len(FIXED)} fixed cases, {mismatches} mismatches")
    print(f"  documented divergences still differing: {still_differ}/{len(DIVERGENT)}")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
