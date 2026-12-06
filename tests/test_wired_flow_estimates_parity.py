#!/usr/bin/env python3
"""The flow's native-Anthropic estimates now COMPUTE, with no io script — pinned against live Python.

Background. src/cli/model_metadata_flow.c resolves every collaborator through an injected `io` script, which is
right for the trace oracle (219 baked cases) and useless in a shipping binary: with no script a seam returns None.
Measured before this change, the two native-Anthropic functions therefore returned the REPLAYED term ALONE:

    [{"role":"user","content":"hi"}]                     C=0    PY=9      <- the whole message estimate missing
    [assistant, stamped 300, 400-char thinking]          C=300  PY=310
    [user + thinking, stamped 77]                        C=50   PY=71

300 and 50 are plausible-looking numbers and the wrong quantity, which is the failure mode this whole work keeps
hitting. The fix is a REGISTERED provider (src/cli/mm_builtin_seams.c) consulted only when the io script has no
entry for the seam name, so every scripted harness case keeps its exact behaviour while the binary computes.

This test builds that wiring the way the binary does -- harness + provider + the real chain objects -- feeds cases
with NO io, and diffs against live Python. Foreign symbols (http/path) are stubbed because they are not on the
path under test; everything the chain touches (antr_*, the estimators, the image price) is the REAL object.

Usage: python tests/test_wired_flow_estimates_parity.py
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
_WINLIBS_ROOT = os.path.dirname(os.environ.get("WINLIBS", r"C:\winlibs\mingw64").rstrip("\\/"))
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
BIN = os.path.join(REPO, ".testbin")

SRCS = [
    "tests/t_port_model_metadata_flow.c",
    "lib/libjson/json.c",
    "src/cli/mm_builtin_seams.c",
    "src/agent/anthropic_message_convert.c",
    "src/agent/anthropic_adapter_ports.c",
    "src/agent/provider_metadata.c",
    "src/agent/image_token_cost.c",
]
INCLUDES = ["-I", "include/compat", "-I", "include", "-I", "lib", "-I", "src", "-I", "lib/libjson",
            "-I", "lib/libregex", "-I", "lib/libhash", "-I", "lib/libcrypto", "-I", os.path.join(_WINLIBS_ROOT, "extra-inc"),
            "-D_GNU_SOURCE", "-include", "hermes_win32.h"]

# Never stub these: they ARE the behaviour under test. A stub here deletes the port from the measurement.
PROTECTED = ("antr_", "stamped_reasoning_tokens", "estimate_tokens_rough_text", "w8_imagetoken_c457d3_current",
             "estimate_messages_tokens_rough", "estimate_request_tokens_rough")

CASES = [
    {"func": "estimate_native_anthropic_messages_tokens_rough", "in": {"messages": [
        {"role": "user", "content": "hi"}]}},
    {"func": "estimate_native_anthropic_messages_tokens_rough", "in": {"messages": []}},
    {"func": "estimate_native_anthropic_messages_tokens_rough", "in": {"messages": [
        {"role": "user", "content": "hello world"},
        {"role": "assistant", "content": "a",
         "reasoning_details": [{"type": "thinking", "thinking": "x" * 200}],
         "display_metadata": {"reasoning_tokens": 77}}]}},
    {"func": "estimate_native_anthropic_messages_tokens_rough", "in": {"messages": [
        {"role": "assistant", "content": "a",
         "anthropic_content_blocks": [{"type": "thinking", "thinking": "y" * 400, "signature": "s"}],
         "_replayed_reasoning_tokens": 300}]}},
    {"func": "estimate_native_anthropic_messages_tokens_rough", "in": {"messages": [
        {"role": "user", "content": "q"},
        {"role": "assistant", "content": "a1", "reasoning_content": "r" * 300},
        {"role": "assistant", "content": "a2", "reasoning_content": "r" * 300}]}},
    {"func": "estimate_native_anthropic_request_tokens_rough", "in": {
        "messages": [{"role": "user", "content": "hi"}], "system_prompt": "be brief",
        "tools": [{"name": "t", "description": "d", "parameters": {"type": "object"}}]}},
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
import agent.model_metadata as m
out = []
for c in json.load(sys.stdin):
    msgs = c["in"]["messages"]
    if c["func"] == "estimate_native_anthropic_messages_tokens_rough":
        out.append(m.estimate_native_anthropic_messages_tokens_rough(msgs))
    else:
        out.append(m.estimate_native_anthropic_request_tokens_rough(
            msgs, system_prompt=c["in"].get("system_prompt", ""), tools=c["in"].get("tools")))
print(json.dumps(out))
'''


def build() -> str:
    exe = os.path.join(BIN, "wired_flow_est.exe")
    stub = os.path.join(BIN, "wired_flow_est_stubs.c")
    os.makedirs(BIN, exist_ok=True)
    stubs: list[str] = []
    for _ in range(20):
        extra = [stub] if stubs else []
        cmd = [CC] + [os.path.join(REPO, s) for s in SRCS] + extra + INCLUDES + ["-o", exe, "-lws2_32"]
        res = subprocess.run(cmd, cwd=REPO, capture_output=True, text=True)
        if res.returncode == 0:
            return exe
        cerr = [l for l in res.stderr.splitlines() if re.search(r"\.c:\d+:\d+: error:", l)]
        if cerr:
            print("compile error:\n" + cerr[0], file=sys.stderr)
            raise SystemExit(2)
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        missing = [m for m in missing if m not in stubs
                   and not any(m.startswith(p) or m == p for p in PROTECTED)]
        if not missing:
            print("cannot link:\n" + res.stderr[-1200:], file=sys.stderr)
            raise SystemExit(2)
        stubs += missing
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))
    raise SystemExit("stub loop did not converge")


def main() -> int:
    exe = build()
    want = json.loads(subprocess.run([PYBIN, "-c", PY_SCRIPT,
                                      os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")],
                                     input=json.dumps(CASES), capture_output=True, text=True).stdout)
    assert len(want) == len(CASES), (len(want), len(CASES))

    bad = 0
    for idx, (case, w) in enumerate(zip(CASES, want)):
        line = json.dumps(case)
        out = subprocess.run([exe], input=line + "\n", capture_output=True, text=True, cwd=REPO).stdout.strip()
        if not out:
            print(f"EMPTY OUTPUT case {idx}")
            bad += 1
            continue
        got = json.loads(out.splitlines()[0])["out"]["ret"]
        if got != w:
            bad += 1
            print(f"MISMATCH case {idx} ({case['func'][:44]}): C={got!r} PY={w!r}")

    nonzero = sum(1 for w in want if w)
    print(f"wired flow estimates: {len(CASES)} cases, {bad} mismatches; {nonzero} non-zero expectations")
    if nonzero == 0:
        print("  every expectation is 0 -- the wiring is not being exercised")
        return 1
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
