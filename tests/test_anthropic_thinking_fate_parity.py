#!/usr/bin/env python3
"""Parity: antr_anthropic_thinking_fate vs LIVE Python _anthropic_thinking_fate.

This is the FIRST piece of the native-Anthropic accounting chain. `native_anthropic_row_costs` prices an
assistant row's signed thinking at the provider-reported count instead of its readable summary, and whether a
signature survives conversion is decided here, per row:

    "keep"   the signed thinking ships as-is
    "demote" an ORPHANED tool call killed the signature, so only the readable text ships
    "drop"   a second consecutive assistant row is merged into the first and loses its thinking
             (and if that row was itself demoted, the group HEAD is demoted too)

Three subtleties are easy to lose and each has a case below:
  * a None/system row is skipped WITHOUT updating prev_role;
  * a "tool" row counts as "user" for role merging (prev_role = "user");
  * tool-call ids are compared AFTER _sanitize_tool_id, so "call#1" matches "call_1".

Usage: python tests/test_anthropic_thinking_fate_parity.py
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
    # plain conversation: one assistant, nothing orphaned
    [{"role": "user", "content": "q"}, {"role": "assistant", "content": "a"}],
    # tool call WITH its result right after -> keep
    [{"role": "assistant", "content": "a", "tool_calls": [{"id": "call_1"}]},
     {"role": "tool", "tool_call_id": "call_1", "content": "r"}],
    # tool call WITHOUT a result -> demote
    [{"role": "assistant", "content": "a", "tool_calls": [{"id": "call_1"}]},
     {"role": "user", "content": "next"}],
    # result id differs only after sanitisation ("call#1" -> "call_1") -> keep
    [{"role": "assistant", "content": "a", "tool_calls": [{"id": "call#1"}]},
     {"role": "tool", "tool_call_id": "call_1", "content": "r"}],
    # two consecutive assistants -> second drops
    [{"role": "user", "content": "q"},
     {"role": "assistant", "content": "a1"},
     {"role": "assistant", "content": "a2"}],
    # consecutive assistants where the SECOND is orphaned -> head demoted AND second dropped
    [{"role": "user", "content": "q"},
     {"role": "assistant", "content": "a1"},
     {"role": "assistant", "content": "a2", "tool_calls": [{"id": "x9"}]}],
    # a tool row separates them -> NOT consecutive (tool counts as user)
    [{"role": "assistant", "content": "a1"},
     {"role": "tool", "tool_call_id": "x", "content": "r"},
     {"role": "assistant", "content": "a2"}],
    # system rows are skipped and do not break an assistant run
    [{"role": "assistant", "content": "a1"},
     {"role": "system", "content": "s"},
     {"role": "assistant", "content": "a2"}],
    # non-dict row: role None -> skipped
    [42, {"role": "assistant", "content": "a"}],
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.message_sanitization import _anthropic_thinking_fate as f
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
json_t *antr_anthropic_thinking_fate(const json_t *messages);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
static void print_json_str_array(json_t *a) {
    fputc('[', stdout);
    for (size_t i = 0; i < a->c.count; i++) {
        if (i) fputs(", ", stdout);
        printf("\"%s\"", a->c.items[i]->str_val ? a->c.items[i]->str_val : "");
    }
    fputc(']', stdout);
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    _setmode(_fileno(stdout), _O_BINARY);
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *j = json_parse(in, NULL);
    json_t *fate = antr_anthropic_thinking_fate(j);
    if (!fate) { fputs("\001NULL", stdout); return 0; }
    print_json_str_array(fate);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "anthropic_adapter_ports.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "fate_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=antr_anthropic_thinking_fate", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "fate_drv.c")
    exe = os.path.join(bindir, "fate_drv.exe")
    stub = os.path.join(bindir, "fate_stubs.c")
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
    assert len(expected) == len(CASES), (len(expected), len(CASES))

    casefile = os.path.join(bindir, "fate_in.json")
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
            print(f"MISMATCH case {idx}: C={got} PY={want}")

    states = {s for row in expected for s in row}
    print(f"thinking fate parity: {len(CASES)} cases, {mismatches} mismatches; states covered: {sorted(states)}")
    if not {"keep", "demote", "drop"} <= states:
        print("  the corpus does not exercise all three fates -- fix the fixtures")
        return 1
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
