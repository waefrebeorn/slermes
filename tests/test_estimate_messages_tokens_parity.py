#!/usr/bin/env python3
"""Parity: estimate_messages_tokens_rough vs LIVE Python -- the compaction pre-flight estimate.

This function decides when compaction fires, so a wrong number is not cosmetic: too small and the session
rides the provider ceiling with the preflight staying quiet. It was previously computing ceil(content_chars/4)
and was measured 1-per-message LOW (10 vs 11, 16 vs 18, 1526 vs 1527).

Python's rule:
    estimate_tokens_rough(str(_wire_message_shadow(msg)))   per message
  + images * current_image_token_cost()

Now implemented over three layers that were each verified separately:
  * pm_wire_shadow      -- only what the provider receives (PERSISTENCE_ONLY fields dropped, api_content
                           sidecar substituting content, image payloads replaced by [stripped], reasoning
                           dropped when reasoning_content is present, encrypted_content blanked)
  * cpy_repr_json       -- CPython-compatible repr, including the quote-selection rule
  * estimate_tokens_rough_text -- CJK-dense 1 token/char, else ceil(UTF-8 bytes/4)

codex replay accounting was implemented against measurements taken from this same corpus and closes the gap
that used to be listed here. Three things were wrong at once, and only fixtures that differ in ONE field made
them separable:

  * the ciphertext was PRICED AS TEXT. `codex_reasoning_items` is not in unpriced_replay_fields -- the reference
    keeps the items and prices their blanked form (`"encrypted_content": ""`), charging the real size through
    codex_reasoning_replay_tokens(). The C serialised a 400-char blob into the shadow: C=129 vs PY=58 on a
    single reasoning item.
  * replay was never added at all, so a stamped row (display_metadata.reasoning_tokens = 250) read 129 vs 279.
  * compaction checkpoints must be EXCLUDED from replay pricing (C=129 vs PY=29 for a compaction-only row).

The per-issuer rate is part of the rule, not a detail: the default is 13.5 chars/token and xai_responses is
1.6, so the same 400-char item is 29 tokens for one issuer and 250 for the other (both are cases here).

STILL NOT IMPLEMENTED: charge_stale_thinking=False (the C signature takes no flag; the compressor's budget walk
is the caller that would need it), and carrier keys registered by a provider profile beyond the core unpriced
set.

Usage: python tests/test_estimate_messages_tokens_parity.py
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
    [{"role": "user", "content": "hello world"}],                       # the original 10-vs-11 case
    [{"role": "user", "content": [{"type": "text", "text": "abc"},
                                  {"type": "image_url", "image_url": {"url": "x"}}]}],  # 1526 vs 1527
    [{"role": "user", "content": "a"}, {"role": "assistant", "content": "bb"}],        # 16 vs 18
    [{"role": "user", "content": "x", "timestamp": 1234, "message_uid": "u1",
      "display_metadata": {"a": 1}}],                                   # persistence-only fields dropped
    [{"role": "assistant", "content": "hi", "reasoning": "LONG" * 100,
      "reasoning_content": "R" * 50}],                                  # reasoning dup dropped
    [{"role": "assistant", "content": "hi", "reasoning": "LONG" * 100}],  # reasoning counted when alone
    [{"role": "user", "content": "old", "api_content": "api text"}],    # sidecar substitutes content
    [{"role": "tool", "content": "t", "encrypted_content": "CIPHER" * 200}],   # opaque blob not priced
    [{"role": "assistant", "content": "z", "encrypted_content": "CIPHER" * 100}],
    # ── codex replay accounting (documented as NOT implemented) ───────────────────────────────────────────
    # One reasoning item of 400 chars at the 13.5 chars/token default -> int(400/13.5) = 29 billed tokens.
    [{"role": "assistant", "content": "ok",
      "codex_reasoning_items": [{"type": "reasoning", "encrypted_content": "X" * 400}]}],
    # A provider-reported stamp wins over the char-based legacy estimate.
    [{"role": "assistant", "content": "ok",
      "codex_reasoning_items": [{"type": "reasoning", "encrypted_content": "X" * 400}],
      "display_metadata": {"reasoning_tokens": 250}}],
    # xai_responses issuer charges at 1.6 chars/token -> int(400/1.6) = 250.
    [{"role": "assistant", "content": "ok",
      "codex_reasoning_items": [{"type": "reasoning", "encrypted_content": "X" * 400,
                                 "_issuer_kind": "xai_responses"}]}],
    # A converted Responses ``reasoning`` INPUT item (no role) is priced too.
    [{"type": "reasoning", "encrypted_content": "X" * 400}],
    # Compaction checkpoints are excluded from replay pricing entirely.
    [{"role": "assistant", "content": "ok",
      "codex_reasoning_items": [{"type": "compaction", "encrypted_content": "X" * 400}]}],
    # ── image carriers other than `content` as an array ──────────────────────────────────────────────────
    # _count_image_tokens charges FOUR carrier shapes. The C read only the first, so an image arriving by any
    # other route cost 0 instead of the per-image price (a ~1500-token miss each, the exact direction that lets
    # a session ride the provider ceiling).
    [{"role": "assistant", "content": "ok",
      "_anthropic_content_blocks": [{"type": "image"}]}],
    [{"role": "user", "content": {"_multimodal": True, "text_summary": "pic",
                                  "content": [{"type": "image_url"}]}}],
    [{"role": "tool", "content": "done", "output": [{"type": "input_image"}]}],
    # Two carriers in one message must both be charged, not just the first found.
    [{"role": "user", "content": [{"type": "image"}],
      "output": [{"type": "image"}], "_anthropic_content_blocks": [{"type": "image"}]}],
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.model_metadata import estimate_messages_tokens_rough as f
print(json.dumps([f(m) for m in json.load(sys.stdin)]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
int estimate_messages_tokens_rough(const json_t *messages);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *j = json_parse(in, NULL);
    printf("%d", estimate_messages_tokens_rough(j));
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
    glob = os.path.join(bindir, "pm_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=estimate_messages_tokens_rough", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "emt_drv.c")
    exe = os.path.join(bindir, "emt_drv.exe")
    stub = os.path.join(bindir, "emt_stubs.c")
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

    casefile = os.path.join(bindir, "emt_in.json")
    mismatches = 0
    for case, want in zip(CASES, expected):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        out = subprocess.run([exe, casefile], capture_output=True).stdout.decode().strip()
        if not out:
            mismatches += 1; print(f"EMPTY OUTPUT for {json.dumps(case)[:60]}"); continue
        got = int(out)
        if got != want:
            mismatches += 1
            print(f"MISMATCH C={got} PY={want} for {json.dumps(case)[:70]}")

    print(f"estimate_messages_tokens_rough parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
