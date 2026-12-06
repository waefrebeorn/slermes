#!/usr/bin/env python3
"""Behavioural parity test: trace_upload's _tu_dump_obj_strings vs Python json.dumps.

This renders the "spaced" form json.dumps produces for objects whose values are all strings, and it
emitted values RAW. json.dumps escapes everything it writes, so the port disagreed with Python on any
value that was not plain ASCII:

  * a value containing a double quote produced INVALID JSON -- `{"quote": "say "hi""}`;
  * backslashes, tabs, CRs and newlines went out raw instead of \\, \\t, \\r, \\n;
  * non-ASCII stayed UTF-8 where json.dumps (ensure_ascii=True) writes \\uXXXX, including surrogate
    pairs above U+FFFF;
  * other C0 controls were not escaped at all.

Anything hashed or compared from this text therefore differed from Python for any non-trivial value.
Now escaped to CPython's rules: \\" \\\\ \\b \\f \\n \\r \\t, C0 controls as \\u00XX, code points above
0x7E as \\uXXXX with a surrogate pair above U+FFFF -- for keys as well as values.

The test globalises the static symbol in a copy of the REAL object rather than re-typing the function.

Usage: python tests/test_trace_upload_escape_parity.py
"""
from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
OBJCOPY = os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "objcopy.exe")
CASES = [
    {"a": "x"},
    {"a": "x", "b": "y"},
    {"a": ""},
    {"z": "1", "a": "2"},
    {"tab": "a\tb"},
    {"nl": "a\nb"},
    {"cr": "a\rb"},
    {"quote": 'say "hi"'},
    {"back": "a\\b"},
    {"unicode": "caf\u00e9"},
    {"both": 'a"b\\c'},
    {"emoji": "\U0001F600"},          # surrogate pair above U+FFFF
    {"ctrl": "a\x01b"},
    {"mix": 'x\ty"z\\w'},
    {'quote_key"': "v"},              # the KEY needs escaping too
    {"spaced": "  pad  "},
]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
void *hermes_redact_force(void) { return 0; }   /* not on the tested path */
char *_tu_dump_obj_strings(const json_t *o);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *j = json_parse(in, NULL); if (!j) return 5;
    char *o = _tu_dump_obj_strings(j);
    if (!o) { printf("\001NULL"); return 0; }
    fwrite(o, 1, strlen(o), stdout);
    free(o); json_free(j);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "trace_upload.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/agent/trace_upload.c first", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "tu_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=_tu_dump_obj_strings", glob], capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "tu_drv.c")
    exe = os.path.join(bindir, "tu_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    b = subprocess.run([CC, src, glob, os.path.join(REPO, "lib", "libjson", "json.c"),
                        "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
                        "-I", os.path.join(REPO, "lib", "libjson"), "-D_GNU_SOURCE", "-o", exe],
                       capture_output=True, text=True)
    if b.returncode != 0:
        print(b.stderr[-1200:], file=sys.stderr)
        return 2

    casefile = os.path.join(bindir, "tu_in.json")
    mismatches = 0
    for case in CASES:
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        p = subprocess.run([exe, casefile], capture_output=True)
        want = json.dumps(case)
        if p.returncode != 0:
            mismatches += 1
            print(f"CRASH rc={hex(p.returncode & 0xFFFFFFFF)} for {str(case)[:60]}")
            continue
        got = p.stdout.decode("utf-8", "replace")
        if got != want:
            mismatches += 1
            print(f"DIFF in={want!r}\n  C ={got!r}")
    print(f"trace_upload escape parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
