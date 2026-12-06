#!/usr/bin/env python3
"""Parity: estimate_request_tokens_rough vs LIVE Python -- the preflight request estimate.

Python sums three independently-computed terms, and the C implemented only the middle one faithfully:

    total  = estimate_tokens_rough(system_prompt)                 # CJK-dense 1 token/char, else ceil(UTF-8/4)
           + estimate_messages_tokens_rough(messages)             # delegated; measured separately (14/14)
           + _estimate_tools_tokens_rough(tools)                  # per tool: len(name)+len(description)
                                                                  #   + len(compact JSON of parameters), ceil/4

The C had `(strlen(system_prompt) + 3) / 4` and `(strlen(json_serialize(tools)) + 3) / 4`. Both look equivalent
to a reviewer and neither is:

  * strlen IS bytes, so the system term matches for ASCII and for Cyrillic/Greek (2 bytes/char) -- and silently
    UNDER-counts CJK, where the reference charges one token per dense codepoint;
  * serialising the whole tools array counts every key name, brace and quote in the envelope, while the
    reference sums only name + description + the PARAMETERS object. The envelope is a large constant per tool,
    so the C over-counts a small schema and drifts differently as tools grow.

Fixtures are chosen so each term can fail alone: system-only ASCII, system-only CJK, tool-only with a bare
shape, tool-only with the `function` wrapper, and a combined case.

Usage: python tests/test_estimate_request_tokens_parity.py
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

TOOL_WRAPPED = {"type": "function",
                "function": {"name": "read_file", "description": "Read a file from disk",
                             "parameters": {"type": "object",
                                            "properties": {"path": {"type": "string"}},
                                            "required": ["path"]}}}
TOOL_BARE = {"name": "ping", "description": "Ping the service",
             "parameters": {"type": "object", "properties": {}}}
TOOL_BIG = {"type": "function",
            "function": {"name": "search", "description": "Search " + "wide " * 40,
                         "parameters": {"type": "object",
                                        "properties": {"q": {"type": "string", "description": "query " * 20}},
                                        "required": ["q"]}}}

CASES = [
    {"system": "You are a helpful assistant.", "messages": [], "tools": []},
    {"system": "", "messages": [{"role": "user", "content": "hello world"}], "tools": []},
    {"system": "\u4f60\u597d\u4e16\u754c", "messages": [], "tools": []},            # CJK system prompt
    {"system": "abc", "messages": [], "tools": [TOOL_WRAPPED]},
    {"system": "", "messages": [], "tools": [TOOL_BARE]},                            # bare (unwrapped) tool
    {"system": "", "messages": [], "tools": [TOOL_WRAPPED, TOOL_BARE, TOOL_BIG]},
    {"system": "sys", "messages": [{"role": "user", "content": "hi"},
                                   {"role": "assistant", "content": "yo"}],
     "tools": [TOOL_BIG]},
    # A tool with NO parameters object: Python's `or {}` contributes json.dumps({}) == "{}" (2 chars), not 0.
    {"system": "", "messages": [], "tools": [{"name": "bare", "description": "no params"}]},
    # Non-CJK multibyte: Cyrillic is 2 bytes/char, so ceil(bytes/4) is the reference rule -- NOT 1/char.
    {"system": "\u041f\u0440\u0438\u0432\u0435\u0442, \u043c\u0438\u0440", "messages": [], "tools": []},
    # An empty tools array must add nothing at all (falsy in Python; a pointer test adds "[]" -> 1).
    {"system": "abc", "messages": [], "tools": []},
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.model_metadata import estimate_request_tokens_rough as f
cases = json.load(sys.stdin)
print(json.dumps([f(c["messages"], system_prompt=c["system"], tools=c["tools"]) for c in cases]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
int estimate_request_tokens_rough(const json_t *messages, const char *system_prompt, const json_t *tools);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *doc = json_parse(in, NULL);
    const char *sys = json_get_str(doc, "system", "");
    json_t *msgs = json_obj_get(doc, "messages");
    json_t *tools = json_obj_get(doc, "tools");
    printf("%d", estimate_request_tokens_rough(msgs, sys, tools));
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
    glob = os.path.join(bindir, "ert_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=estimate_request_tokens_rough", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "ert_drv.c")
    exe = os.path.join(bindir, "ert_drv.exe")
    stub = os.path.join(bindir, "ert_stubs.c")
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

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(CASES),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)
    assert len(expected) == len(CASES), (len(expected), len(CASES))

    casefile = os.path.join(bindir, "ert_in.json")
    mismatches = 0
    for idx, (case, want) in enumerate(zip(CASES, expected)):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        out = subprocess.run([exe, casefile], capture_output=True).stdout.decode().strip()
        if not out:
            mismatches += 1
            print(f"EMPTY OUTPUT for case {idx}")
            continue
        got = int(out)
        if got != want:
            mismatches += 1
            label = "system-only" if not case["messages"] and not case["tools"] else (
                    "tools-only" if not case["messages"] else "combined")
            print(f"MISMATCH [{label}] C={got} PY={want}  system={case['system'][:12]!r} "
                  f"tools={len(case['tools'])} msgs={len(case['messages'])}")

    print(f"estimate_request_tokens_rough parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
