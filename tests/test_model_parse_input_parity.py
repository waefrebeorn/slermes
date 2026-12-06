#!/usr/bin/env python3
"""Behavioural parity test: model_parse_model_input vs LIVE Python parse_model_input.

Three defects this covers, all measured before the fix:

  1. PROVIDER TABLE. The C used PROVIDER_MODELS[].provider -- a MODEL catalogue -- as its known-provider
     set. That over-accepts: "openai" is NOT in Python's 141-name
     set(_PROVIDER_LABELS) | set(_PROVIDER_ALIASES) | {"openrouter","custom"}, so Python keeps
     "openai:gpt-4o" whole as the model under the current provider, while the C split it into
     provider="openai". The table is now generated from Python (scripts/gen_known_provider_names.py).
  2. CUSTOM ASSUMPTION. The C assumed every custom:<name> was configured, answering
     provider="custom:other" for "custom:other:x" where Python answers ("custom", "other:x"). The function
     now takes the configured set, like Python's custom_ids parameter.
  3. NO COVERAGE AT ALL. Its gate emitted literal cups, so none of this had ever been exercised.

Usage: python tests/test_model_parse_input_parity.py
"""
from __future__ import annotations

import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

# (raw, current_provider) with NO configured custom ids
PLAIN = [
    ("anthropic/claude-3.5-sonnet:beta", "openrouter"),   # colon inside a model path
    ("openai:gpt-4o", "nous"),                            # "openai" is NOT a known provider
    ("nous:hermes-4", "openai"),                          # known provider
    ("gpt-4o", "nous"),                                   # no colon at all
    ("  openai:gpt-4o  ", "nous"),                        # padded
    ("unknownprov:model", "nous"),                        # unknown provider -> whole thing is the model
    (":noext", "nous"),                                   # colon at index 0
    ("nous:", "nous"),                                    # empty model -> not a split
    ("Nous:Hermes", "openai"),                            # provider part is lowercased
    ("openrouter:x:y", "nous"),
    ("custom", "nous"),
]

# (raw, configured custom ids), current_provider is "nous"
CFG = [
    ("custom:mine:my-model", ["custom:mine"]),            # configured -> provider "custom:mine"
    ("custom:other:x", ["custom:mine"]),                  # NOT configured -> ("custom", "other:x")
    ("custom:mine:my-model", []),                         # nothing configured
    ("custom:other:x", []),
    ("custom:x", []),                                     # single colon
    ("custom:mine:deep:model", ["custom:mine"]),          # model keeps its own colon
    ("custom:mine", ["custom:mine"]),                     # no model part
]

DRIVER = r"""
#include <stdio.h>
#include <string.h>
char *provider_models_cache_path() { return 0; }
char *credential_fingerprint() { return 0; }
void model_parse_model_input(const char *raw, const char *cur, const char *cfg,
                             char *p, size_t pn, char *m, size_t mn);
int main(int argc, char **argv) {
    if (argc < 4) return 2;
    static char p[4096], m[4096];
    model_parse_model_input(argv[1][0] ? argv[1] : NULL, argv[2],
                            argv[3][0] ? argv[3] : NULL, p, sizeof p, m, sizeof m);
    printf("%s\t%s\n", p, m);
    return 0;
}
"""

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from hermes_cli.models import parse_model_input
plain, withcfg = json.load(sys.stdin)
out = [list(parse_model_input(r, c, custom_ids=set()) or (None, None)) for r, c in plain]
out += [list(parse_model_input(r, "nous", custom_ids=set(cfg)) or (None, None)) for r, cfg in withcfg]
print(json.dumps(out))
'''


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    src = os.path.join(bindir, "pmi_drv.c")
    exe = os.path.join(bindir, "pmi_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    obj = os.path.join(REPO, "src", "hermes_cli", "model_catalog.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/hermes_cli/model_catalog.c first", file=sys.stderr)
        return 2
    cmd = [CC, src, obj, os.path.join(REPO, "lib", "libjson", "json.c"),
           "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson"), "-D_GNU_SOURCE", "-o", exe]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-1500:], file=sys.stderr)
        return 2

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps([PLAIN, CFG]),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-1200:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    mismatches = 0
    idx = 0
    for raw, cur in PLAIN:
        got = subprocess.run([exe, raw, cur, ""], capture_output=True, text=True).stdout.rstrip("\n")
        gp, gm = got.split("\t") if "\t" in got else (got, "")
        if [gp, gm] != expected[idx]:
            mismatches += 1
            print(f"MISMATCH {raw!r} current={cur!r}\n  C =[{gp!r}, {gm!r}]\n  PY={expected[idx]}")
        idx += 1
    for raw, cfg in CFG:
        got = subprocess.run([exe, raw, "nous", ",".join(cfg)], capture_output=True, text=True).stdout.rstrip("\n")
        gp, gm = got.split("\t") if "\t" in got else (got, "")
        if [gp, gm] != expected[idx]:
            mismatches += 1
            print(f"MISMATCH {raw!r} configured={cfg}\n  C =[{gp!r}, {gm!r}]\n  PY={expected[idx]}")
        idx += 1

    print(f"parse_model_input parity: {idx} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
