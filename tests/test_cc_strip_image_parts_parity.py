#!/usr/bin/env python3
"""Behavioural parity test: cc_strip_image_parts_from_parts vs LIVE Python _strip_images_from_content.

TWO findings, and the second is why this function had never been tested:

1. WRONG PLACEHOLDER. The C substituted "[screenshot removed to save context]"; live Python substitutes
   "[Attached image -- stripped after compression]" (em dash). The placeholder is MODEL-VISIBLE -- it is
   the text the model reads where an image used to be -- so every stripped screenshot in a compacted tool
   result was telling the model something Python never says.

2. PHANTOM BINDING. Its PoP annotation named agent/context_compressor.py::_strip_image_parts_from_parts,
   a function that does not exist (Python has _strip_images_from_content / _replace_image_parts). A gate
   bound to a non-existent function cannot fail honestly -- it is unverifiable by construction. The
   annotation now names the real counterpart.

Every driver written earlier in this session STUBBED this symbol to get a link, so it was exercised by
nothing until now. That is the general lesson: a stub that exists to satisfy the linker silently removes
the function from every test that uses that link line.

Usage: python tests/test_cc_strip_image_parts_parity.py
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

CASES = [
    [{"type": "image"}],
    [{"type": "text", "text": "hi"}, {"type": "image_url", "image_url": {"url": "x"}}],
    [{"type": "text", "text": "only text"}],
    [],
    "not a list",
    [{"type": "image"}, {"type": "image"}],
    [{"type": "input_image"}],
    [7, {"type": "image"}],
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.context_compressor import _strip_images_from_content as f
out = []
for c in json.load(sys.stdin):
    r = f(c)
    out.append(r if isinstance(r, list) else c)   # Python returns the input unchanged when no images
print(json.dumps(out))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
char *cc_strip_image_parts_from_parts(const char *parts_json);
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    char *in = slurp(argv[1]); if (!in) return 4;
    char *r = cc_strip_image_parts_from_parts(in);
    if (!r) { printf("\001NULL"); return 0; }
    fputs(r, stdout);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "context_compressor_ports.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/agent/context_compressor_ports.c first", file=sys.stderr)
        return 2
    src = os.path.join(bindir, "sip_drv.c")
    exe = os.path.join(bindir, "sip_drv.exe")
    stub = os.path.join(bindir, "sip_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "include", "compat"),
           "-I", os.path.join(REPO, "lib"), "-I", os.path.join(REPO, "lib", "libjson"),
           "-I", os.path.join(REPO, "src")]
    jsonc = os.path.join(REPO, "lib", "libjson", "json.c")

    # link, auto-stubbing unresolved symbols (this object drags in most of the compressor)
    stubs: list[str] = []
    while True:
        extra = [stub] if stubs else []
        cmd = [CC, src, obj, jsonc] + extra + inc + ["-D_GNU_SOURCE", "-o", exe]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode == 0:
            break
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", r.stderr)))
        missing = [m for m in missing if m not in stubs]
        if not missing:
            print("cannot link even with stubs:\n" + r.stderr[-1500:], file=sys.stderr)
            return 2
        stubs += missing
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(CASES), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    casefile = os.path.join(bindir, "sip_in.json")
    mismatches = 0
    for case, want in zip(CASES, expected):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        raw = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        got = None if raw.startswith("\x01NULL") else json.loads(raw)
        if got is None:
            got = case          # NULL == "no images, unchanged", which is Python's contract
        if got != want:
            mismatches += 1
            print(f"MISMATCH in={str(case)[:40]}\n  C ={str(got)[:110]}\n  PY={str(want)[:110]}")

    print(f"cc_strip_image_parts_from_parts parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
