#!/usr/bin/env python3
"""Parity: arh_tool_call_id_variants vs LIVE Python session_rules.turns.tool_call_id_variants.

All pairing aliases of ONE tool call: call_id / id / response_item_id, each stripped and split on '|',
because Responses bridges may carry ``call_id|response_item_id`` as a single string. Two rows alias the
same call only if these sets intersect -- so a missing variant silently orphans a tool result.

Measured CORRECT on 12 cases; this is a regression guard, not a fix. Python returns a frozenset, so the test
compares SETS (order is not part of the contract) while still checking the C produced the right members.

Usage: python tests/test_arh_tool_call_id_variants_parity.py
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
    {"call_id": "call_1"},
    {"id": "call_1"},
    {"call_id": "call_1", "id": "call_1"},
    {"call_id": "call_1|resp_2"},          # bridge spelling: both halves are aliases
    {"call_id": " call_1 ", "id": "x|y"},  # whitespace around each raw value
    {"response_item_id": "resp_9"},
    {"call_id": ""},
    {"call_id": None},
    {"call_id": 7},                        # non-string -> ignored
    {"call_id": "a|b|c"},
    {"other": "z"},
    {},
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from session_rules.turns import tool_call_id_variants as f
print(json.dumps([sorted(f(c)) for c in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
int arh_tool_call_id_variants(const json_t *tc, char **out, int out_max);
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
    char *out[64];
    int n = arh_tool_call_id_variants(j, out, 64);
    for (int i = 0; i < n; i++) printf("%s\n", out[i]);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "agent_runtime_pure.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/agent/agent_runtime_pure.c first", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "arh_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=arh_tool_call_id_variants", glob], capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "tid_drv.c")
    exe = os.path.join(bindir, "tid_drv.exe")
    stub = os.path.join(bindir, "tid_stubs.c")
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

    casefile = os.path.join(bindir, "tid_in.json")
    mismatches = 0
    for case, want in zip(CASES, expected):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        raw = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        got = sorted(x for x in raw.split("\n") if x)
        if got != want:
            mismatches += 1
            print(f"MISMATCH {case} -> C={got} PY={want}")

    print(f"arh_tool_call_id_variants parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
