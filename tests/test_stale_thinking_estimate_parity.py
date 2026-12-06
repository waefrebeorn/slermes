#!/usr/bin/env python3
"""Parity: estimate_messages_tokens_rough_ex(messages, charge_stale_thinking) vs LIVE Python.

`charge_stale_thinking=False` mirrors the tail-budget walk (context_compressor._estimate_msg_budget_tokens):
on non-echo routes stale reasoning rides the wire only for the NEWEST assistant turn, so charging it on older
rows keeps the compaction TRIGGER in a different size class from the walk that excludes it -- reasoning-heavy
sessions then fire preflight forever.

The rule, from agent/model_metadata.py:
    _STALE_THINKING_ESTIMATE_KEYS = ("reasoning", "reasoning_content")
    newest = index of the LAST row whose role == "assistant"
    every OTHER assistant row that carries a truthy value for either key loses BOTH keys
    (all other rows are passed through untouched -- including user rows that happen to have the keys)

Both settings are compared, so a port that ignored the flag entirely cannot pass: cases 1 and 2 give different
answers for True and False, and the suite asserts the C changes with the flag the same way Python does.

Usage: python tests/test_stale_thinking_estimate_parity.py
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

REASON = "deep-thought " * 40

CASES = [
    # two assistant rows carrying reasoning -> stale drop must change the answer
    [{"role": "user", "content": "q"},
     {"role": "assistant", "content": "a1", "reasoning_content": REASON},
     {"role": "user", "content": "q2"},
     {"role": "assistant", "content": "a2", "reasoning_content": REASON}],
    # only the newest assistant carries reasoning -> nothing stale to strip
    [{"role": "assistant", "content": "a", "reasoning_content": REASON}],
    # legacy `reasoning` key (not reasoning_content) on a stale row
    [{"role": "user", "content": "q"},
     {"role": "assistant", "content": "a1", "reasoning": REASON},
     {"role": "assistant", "content": "a2"}],
    # a USER row with reasoning is not assistant -> must survive both settings
    [{"role": "user", "content": "u", "reasoning_content": REASON},
     {"role": "assistant", "content": "a", "reasoning_content": REASON}],
    # empty-string reasoning is falsy -> row is not stripped
    [{"role": "assistant", "content": "a1", "reasoning_content": ""},
     {"role": "assistant", "content": "a2", "reasoning_content": REASON}],
    # no assistant rows at all
    [{"role": "user", "content": "only user"}],
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.model_metadata import estimate_messages_tokens_rough as f
cases = json.load(sys.stdin)
print(json.dumps([[f(c, charge_stale_thinking=True), f(c, charge_stale_thinking=False)] for c in cases]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
int estimate_messages_tokens_rough_ex(const json_t *messages, int charge_stale_thinking);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    _setmode(_fileno(stdout), _O_BINARY);
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *j = json_parse(in, NULL);
    int flag = atoi(argv[2]);
    printf("%d", estimate_messages_tokens_rough_ex(j, flag));
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "provider_metadata.o")
    imgobj = os.path.join(REPO, "src", "agent", "image_token_cost.o")
    for f in (obj, imgobj):
        if not os.path.isfile(f):
            print(f"missing {f}", file=sys.stderr)
            return 2
    glob = os.path.join(bindir, "sst_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=estimate_messages_tokens_rough_ex", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "sst_drv.c")
    exe = os.path.join(bindir, "sst_drv.exe")
    stub = os.path.join(bindir, "sst_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson")]
    stubs: list[str] = []
    jsonc = os.path.join(REPO, "lib", "libjson", "json.c")
    while True:
        extra = [stub] if stubs else []
        cmd = [CC, src, glob, jsonc, imgobj] + extra + inc + ["-D_GNU_SOURCE", "-o", exe]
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

    casefile = os.path.join(bindir, "sst_in.json")
    mismatches = 0
    flag_discriminating = 0
    for idx, (case, want) in enumerate(zip(CASES, expected)):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        got = {}
        for flag in (1, 0):
            out = subprocess.run([exe, casefile, str(flag)], capture_output=True).stdout.decode().strip()
            got[flag] = int(out) if out else None
        if want[0] != want[1]:
            flag_discriminating += 1
        if got[1] != want[0] or got[0] != want[1]:
            mismatches += 1
            print(f"MISMATCH case {idx}: C(True)={got[1]} PY={want[0]} | C(False)={got[0]} PY={want[1]}")

    print(f"stale-thinking estimate parity: {len(CASES)} cases x 2 settings, {mismatches} mismatches; "
          f"{flag_discriminating} case(s) where the flag changes the answer")
    if flag_discriminating == 0:
        print("  the corpus cannot discriminate the flag -- fix the fixtures, not the port")
        return 1
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
