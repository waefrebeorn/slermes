#!/usr/bin/env python3
"""Parity: antr_signed_thinking_replay_tokens vs LIVE Python signed_thinking_replay_tokens.

The last arithmetic piece of the native-Anthropic chain, and the one that sets the PRICE of a kept row:

    stamped_reasoning_tokens(msg) or readable_tokens

i.e. the provider-reported count when stamped (the server re-expands the FULL thinking from the signature, so the
readable summary understates it), else the readable text's estimate -- which is 0 for a redacted_thinking block
whose payload is opaque.

The stamp has TWO shapes and the order matters: a top-level `_replayed_reasoning_tokens` (request copies) wins
over `display_metadata.reasoning_tokens` (stored rows). Stamps that are 0, negative, or non-integers are NOT
stamps (Python: isinstance(value, int) and not isinstance(value, bool) and value > 0), so the readable estimate
must survive them. A port that accepted any truthy value would price a row at 0 or at a bool.

Usage: python tests/test_signed_thinking_replay_parity.py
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

# (message, readable_tokens)
CASES = [
    ({"role": "assistant", "_replayed_reasoning_tokens": 250}, 40),                 # top-level stamp wins
    ({"role": "assistant", "display_metadata": {"reasoning_tokens": 99}}, 40),      # stored-row stamp
    ({"role": "assistant", "_replayed_reasoning_tokens": 5,
      "display_metadata": {"reasoning_tokens": 99}}, 40),                           # top-level beats metadata
    ({"role": "assistant"}, 40),                                                    # no stamp -> readable
    ({"role": "assistant", "display_metadata": {"reasoning_tokens": 0}}, 40),       # 0 is NOT a stamp
    ({"role": "assistant", "display_metadata": {"reasoning_tokens": -7}}, 40),      # negative is NOT a stamp
    ({"role": "assistant", "_replayed_reasoning_tokens": True}, 40),                # bool is NOT a stamp
    ({"role": "assistant", "_replayed_reasoning_tokens": "300"}, 40),               # string is NOT a stamp
    ({"role": "assistant", "_replayed_reasoning_tokens": 0}, 0),                    # no stamp, readable 0
    ({"role": "assistant", "display_metadata": {"reasoning_tokens": 12}}, 0),       # stamp rescues a 0 readable
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.replayed_reasoning import signed_thinking_replay_tokens as f
print(json.dumps([f(m, r) for m, r in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
int antr_signed_thinking_replay_tokens(const json_t *msg, int readable_tokens);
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
    json_t *doc = json_parse(in, NULL);          /* [msg_object, readable] */
    if (!doc || doc->type != JSON_ARRAY || doc->c.count != 2) return 5;
    json_t *msg = doc->c.items[0];
    int readable = 0;
    if (doc->c.items[1] && doc->c.items[1]->type == JSON_NUMBER) readable = (int)doc->c.items[1]->num_val;
    printf("%d", antr_signed_thinking_replay_tokens(msg, readable));
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "anthropic_message_convert.o")
    pm = os.path.join(REPO, "src", "agent", "provider_metadata.o")
    adapter = os.path.join(REPO, "src", "agent", "anthropic_adapter_ports.o")   # antr_sanitize_tool_id
    for f in (obj, pm, adapter):
        if not os.path.isfile(f):
            print(f"missing {f}", file=sys.stderr)
            return 2
    glob = os.path.join(bindir, "sst2_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=antr_signed_thinking_replay_tokens", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "sst2_drv.c")
    exe = os.path.join(bindir, "sst2_drv.exe")
    stub = os.path.join(bindir, "sst2_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson")]
    stubs: list[str] = []
    jsonc = os.path.join(REPO, "lib", "libjson", "json.c")
    while True:
        extra = [stub] if stubs else []
        cmd = [CC, src, glob, jsonc, pm, adapter] + extra + inc + ["-D_GNU_SOURCE", "-o", exe]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode == 0:
            break
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        # stamped_reasoning_tokens lives in provider_metadata.o (linked); never stub it or the test measures 0.
        missing = [m for m in missing if m not in stubs and not m.startswith("regex_")
                   and not m.startswith("antr_") and m != "stamped_reasoning_tokens"]
        if not missing:
            print("cannot link:\n" + res.stderr[-1200:], file=sys.stderr)
            return 2
        stubs += missing
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))

    payload = [[m, r] for m, r in CASES]
    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(payload), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    casefile = os.path.join(bindir, "sst2_in.json")
    mismatches = 0
    for idx, ((msg, readable), want) in enumerate(zip(CASES, expected)):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps([msg, readable]))
        out = subprocess.run([exe, casefile], capture_output=True).stdout.decode().strip()
        got = int(out) if out else None
        if got != want:
            mismatches += 1
            print(f"MISMATCH case {idx}: C={got} PY={want} msg={json.dumps(msg)[:70]}")

    stamped = sum(1 for w, (m, r) in zip(expected, CASES) if w != r)
    print(f"signed-thinking replay parity: {len(CASES)} cases, {mismatches} mismatches; "
          f"{stamped} case(s) where the stamp overrides the readable count")
    if stamped == 0:
        print("  no case exercises the stamp override -- fix the fixtures")
        return 1
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
