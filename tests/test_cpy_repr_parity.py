#!/usr/bin/env python3
"""Parity: cpy_repr_json vs CPython repr(), the layer the token estimate sits on top of.

Python's message estimate is estimate_tokens_rough(str(_wire_message_shadow(msg))) -- so the REPR of the
message dict is part of the contract, punctuation included: one space after ':' and after every ',', single
quotes by default, True/False/None, and the CPython quote-selection rule (a string containing ' but no "
switches to double quotes).

This test compares the repr STRINGS, not the resulting token counts. That is a sharper oracle: a token count
rounds away small differences, while a mismatched quote or a missing space shows up immediately. Any future
shadow work therefore has a verified foundation under it.

KNOWN LIMIT: floats are emitted with %.17g (exact integers as %lld). CPython's shortest-round-trip repr is
not reproduced, so a float like 0.1 could differ in text. No message field the estimate reads is a float in
practice; the limitation is stated here rather than discovered later.

Usage: python tests/test_cpy_repr_parity.py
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
VALUES = [
    {"role": "user", "content": "hello world"},
    {"role": "user", "content": "a"},
    {},
    {"role": "user", "content": [{"type": "text", "text": "abc"}]},
    {"k": "it's", "j": 'he said "hi"'},          # CPython switches to double quotes for 'k'
    {"num": 5, "b": True, "n": None},
    {"nested": {"a": [1, 2, {"deep": "x"}]}},
    {"emoji": "\U0001f600", "cjk": "\u65e5\u672c\u8a9e"},
]

PY_SCRIPT = r'''
import sys, json
print(json.dumps([repr(v) for v in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
char *cpy_repr_json(const json_t *v);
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
    json_t *j = json_parse(in, NULL);
    char *r = cpy_repr_json(j);
    if (!r) { fputs("\001NULL", stdout); return 0; }
    fwrite(r, 1, strlen(r), stdout);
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
    r = subprocess.run([OBJCOPY, "--globalize-symbol=cpy_repr_json", glob], capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "repr_drv.c")
    exe = os.path.join(bindir, "repr_drv.exe")
    stub = os.path.join(bindir, "repr_stubs.c")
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

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT], input=json.dumps(VALUES), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    casefile = os.path.join(bindir, "repr_in.json")
    mismatches = 0
    for value, want in zip(VALUES, expected):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(value))
        got = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        if got != want:
            mismatches += 1
            print(f"MISMATCH\n  C ={got!r}\n  PY={want!r}")

    print(f"cpy_repr_json parity: {len(VALUES)} values, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
