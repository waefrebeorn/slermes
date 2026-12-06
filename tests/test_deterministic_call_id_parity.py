#!/usr/bin/env python3
"""Behavioural parity test: deterministic_call_id vs LIVE Python.

Python (agent/message_sanitization.py):
    seed = f"{fn_name}:{arguments}:{index}"
    return f"call_{hashlib.sha256(seed.encode('utf-8', errors='replace')).hexdigest()[:12]}"

The C copy in codex_responses_adapter.c said in a comment that it "matches Python's policy (md5 of joined
content, first 24 hex)". It did not, in three independent ways:
  * MD5 instead of SHA256;
  * 0x1F field separators instead of ':' -- so even the digest input differed;
  * the full 32-char digest instead of the first 12 characters.
Plus a fixed 4096-byte seed buffer that silently truncated long arguments.

Every possible input therefore produced a different id from Python's, which breaks anything that derives a
cache key from a deterministic call id -- the whole point of the function is that replaying the same call
gives the same id so prefix caching stays valid.

A correct port already existed in src/agent/message_sanitization.c; the codex copy had never been
reconciled with it. This test links the REAL crypto implementation (lib/libcrypto) rather than stubbing
the hash, because the hash IS the thing under test.

Usage: python tests/test_deterministic_call_id_parity.py
"""
from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
_WINLIBS_ROOT = os.path.dirname(os.environ.get("WINLIBS", r"C:\winlibs\mingw64").rstrip("\\/"))
OBJCOPY = os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "objcopy.exe")
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

CASES = [
    ("read_file", '{"path":"/tmp/a"}', 0),
    ("read_file", '{"path":"/tmp/a"}', 1),      # index must change the id
    ("", "", 0),
    ("x", "", 0),
    ("tool", '{"a":1}', -1),
    ("caf\u00e9", '{"n":"\u00fc\u00f1\u00ef\u00e7\u00f8d\u00e9"}', 0),   # non-ASCII both sides
    ("long", "z" * 5000, 3),                   # longer than the old 4096 seed buffer
    ("colon", "a:b", 2),                       # separator appears inside a field
]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
char *deterministic_call_id(const char *fn_name, const char *arguments, int index);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *o = json_parse(in, NULL); if (!o) return 5;
    const char *fn = json_string_value_safe(json_object_get(o, "fn"));
    const char *ar = json_string_value_safe(json_object_get(o, "args"));
    json_t *ix = json_object_get(o, "idx");
    int idx = (ix && ix->type == JSON_NUMBER) ? (int)ix->num_val : 0;
    char *r = deterministic_call_id(fn, ar, idx);
    if (!r) { printf("\001NULL"); return 0; }
    fwrite(r, 1, strlen(r), stdout);
    free(r); json_free(o);
    return 0;
}
"""

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from agent.message_sanitization import deterministic_call_id as f
print(json.dumps([f(a, b, c) for a, b, c in json.load(sys.stdin)]))
'''


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "codex_responses_adapter.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/agent/codex_responses_adapter.c first", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "cra_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=deterministic_call_id", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "dci_drv.c")
    exe = os.path.join(bindir, "dci_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    b = subprocess.run([CC, src, glob,
                        os.path.join(REPO, "lib", "libjson", "json.c"),
                        os.path.join(REPO, "lib", "libcrypto", "crypto.c"),   # real hash, not a stub
                        "-I", os.path.join(REPO, "include", "compat"),
                        "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
                        "-I", os.path.join(REPO, "lib", "libjson"), "-I", os.path.join(REPO, "lib", "libcrypto"),
                        "-I", ros.path.join(_WINLIBS_ROOT, "extra-inc"), "-D_GNU_SOURCE", "-include", "hermes_win32.h",
                        "-Wno-implicit-function-declaration",
                        "-L", ros.path.join(_WINLIBS_ROOT, "extra-libs"), "-lcrypto", "-o", exe],
                       capture_output=True, text=True)
    if b.returncode != 0:
        print(b.stderr[-1500:], file=sys.stderr)
        return 2

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(CASES),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-1000:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    casefile = os.path.join(bindir, "dci_in.json")
    mismatches = 0
    for (fn, args, idx), want in zip(CASES, expected):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps({"fn": fn, "args": args, "idx": idx}))
        got = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace")
        if got != want:
            mismatches += 1
            print(f"MISMATCH fn={fn[:24]!r} idx={idx}: C={got!r} PY={want!r}")
    print(f"deterministic_call_id parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
