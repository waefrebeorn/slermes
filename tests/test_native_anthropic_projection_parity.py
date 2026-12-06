#!/usr/bin/env python3
"""Parity: antr_native_anthropic_accounting_projection vs LIVE Python.

THE ASSEMBLY. Every piece this depends on is measured on its own already (thinking fate 9/9, preserved-thinking
8/8, replay carrier 7/7, signed-thinking 10/10); this pins how they combine, which is where the reference's own
comments warn the mistakes live:

  * an assistant shadow carries ONLY {role, content, tool_calls, reasoning_content, cache_control} -- local
    metadata such as timestamp/finish_reason/api_content must not reach it, because Anthropic never sees them;
  * a non-empty string api_content SUBSTITUTES content (a non-string or empty sidecar must not);
  * reasoning_content is dropped when a carrier exists (the converter injects it only when the carrier holds no
    thinking, so charging both double-counts);
  * the thinking cost is 0 for a "drop" row, the STAMP (or readable size) for a signed KEEP row, else readable;
  * non-assistant rows pass through UNCHANGED and cost 0, and only assistant rows appear in the replayed tuple.

Usage: python tests/test_native_anthropic_projection_parity.py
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

THINK = "deep reasoning " * 20

CASES = [
    # 1. signed KEEP row with a stamp: priced at the STAMP, not the readable summary
    [{"role": "user", "content": "q"},
     {"role": "assistant", "content": "a", "api_content": "API",
      "reasoning_content": "should-be-dropped",
      "anthropic_content_blocks": [{"type": "thinking", "thinking": THINK, "signature": "sig"}],
      "_replayed_reasoning_tokens": 700}],
    # 2. signed KEEP row WITHOUT a stamp: priced at the readable estimate
    [{"role": "assistant", "content": "a",
      "anthropic_content_blocks": [{"type": "thinking", "thinking": THINK, "signature": "sig"}]}],
    # 3. UNSIGNED carrier on a keep row: priced at readable, stamp ignored
    [{"role": "assistant", "content": "a",
      "anthropic_content_blocks": [{"type": "thinking", "thinking": THINK}],
      "_replayed_reasoning_tokens": 900}],
    # 4. DROP row (second consecutive assistant): cost 0 regardless of carrier or stamp
    [{"role": "user", "content": "q"},
     {"role": "assistant", "content": "a1",
      "anthropic_content_blocks": [{"type": "thinking", "thinking": THINK, "signature": "s"}]},
     {"role": "assistant", "content": "a2",
      "anthropic_content_blocks": [{"type": "thinking", "thinking": THINK, "signature": "s"}],
      "_replayed_reasoning_tokens": 555}],
    # 5. local metadata must NOT reach the shadow; user row passes through untouched
    [{"role": "user", "content": "u", "timestamp": 12, "message_uid": "x"},
     {"role": "assistant", "content": "a", "timestamp": 99, "finish_reason": "stop"}],
    # 6. non-string and empty api_content must not substitute content
    [{"role": "assistant", "content": "real", "api_content": ""},
     {"role": "assistant", "content": "real2", "api_content": {"not": "a string"}}],
    # 7. tool row passes through as-is and is not in the replayed list
    [{"role": "assistant", "content": "a"}, {"role": "tool", "content": "r"}],
    # 8. reasoning_details carrier (no ordered blocks): signed, stamped
    [{"role": "assistant", "content": "a",
      "reasoning_details": [{"type": "thinking", "thinking": THINK, "signature": "sig2"}],
      "display_metadata": {"reasoning_tokens": 321}}],
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.message_sanitization import native_anthropic_accounting_projection as f
out = []
for msgs in json.load(sys.stdin):
    projected, replayed = f(msgs)
    out.append([projected, list(replayed)])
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
int antr_native_anthropic_accounting_projection(const json_t *messages, json_t **out_projected, json_t **out_replayed);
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
    json_t *msgs = json_parse(in, NULL);
    json_t *proj = NULL, *rep = NULL;
    if (antr_native_anthropic_accounting_projection(msgs, &proj, &rep) != 0) return 6;
    char *ps = proj ? json_serialize(proj) : NULL;
    char *rs = rep ? json_serialize(rep) : NULL;
    printf("[%s, %s]", ps ? ps : "null", rs ? rs : "[]");
    if (ps) free(ps);
    if (rs) free(rs);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    objs = [os.path.join(REPO, "src", "agent", n) for n in (
        "anthropic_message_convert.o", "anthropic_adapter_ports.o", "provider_metadata.o",
        "image_token_cost.o")]
    for f in objs:
        if not os.path.isfile(f):
            print(f"missing {f}", file=sys.stderr)
            return 2
    glob = os.path.join(bindir, "nap_glob.o")
    shutil.copyfile(objs[0], glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=antr_native_anthropic_accounting_projection", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "nap_drv.c")
    exe = os.path.join(bindir, "nap_drv.exe")
    stub = os.path.join(bindir, "nap_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson")]
    stubs: list[str] = []
    jsonc = os.path.join(REPO, "lib", "libjson", "json.c")
    while True:
        extra = [stub] if stubs else []
        cmd = [CC, src, glob] + objs[1:] + [jsonc] + extra + inc + ["-D_GNU_SOURCE", "-o", exe]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode == 0:
            break
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        # antr_* / stamped_reasoning_tokens / estimate_tokens_rough_text are the chain under measurement:
        # stubbing any of them makes this test measure zero instead of the port.
        chain = ("antr_", "stamped_reasoning_tokens", "estimate_tokens_rough_text")
        missing = [m for m in missing if m not in stubs and not m.startswith("regex_")
                   and not any(m.startswith(c) or m == c for c in chain)]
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

    casefile = os.path.join(bindir, "nap_in.json")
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
            print(f"MISMATCH case {idx}:\n  C ={json.dumps(got)[:400]}\n  PY={json.dumps(want)[:400]}")

    zero_rows = sum(1 for w in expected for c in w[1] if c == 0)
    nonzero_rows = sum(1 for w in expected for c in w[1] if c > 0)
    print(f"native-anthropic projection parity: {len(CASES)} cases, {mismatches} mismatches; "
          f"{nonzero_rows} priced rows, {zero_rows} zero-cost rows")
    if nonzero_rows == 0 or zero_rows == 0:
        print("  the corpus must price some rows AND zero others -- fix the fixtures")
        return 1
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
