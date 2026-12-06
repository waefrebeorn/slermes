#!/usr/bin/env python3
"""Behavioural parity test: canon_serialize_sorted vs Python's canonical JSON.

canon_serialize_sorted builds the canonical, key-sorted form of a JSON value -- the text that any hash or
cache key derived from a message is computed over, so a wrong byte is a wrong cache key.

It was broken in three independent ways, only one of which cppcheck named:

  1. TRUNCATED OBJECTS. Every object came out as `{"key":` and nothing else:
         buf[len++] = '"'; buf[len] = ':'; buf[len+1] = '\\0'; len += 2;
     wrote the NUL BETWEEN the colon and the value and then advanced two bytes. The canonical form of any
     object therefore ended after its first separator.
  2. HEAP OVERFLOW ON EVERY WRITE. Both container branches allocated ONE byte and then declared
     `size_t cap = 32`, so everything written before the first growth ran past the block. Small payloads
     survived on heap slack and larger ones died with STATUS_HEAP_CORRUPTION (0xC0000374).
  3. UNCHECKED ALLOCATIONS + A NULL-KEY SORT. keys/idx/buf were used without NULL checks, and keys[i]
     could be NULL (missing key or failed strdup) when the insertion sort called strcmp on it.

Fixed with explicit capacity allocation, correct stride, and an unwind that releases keys[]/idx[] on the
OOM path. cppcheck on this file: 16 findings -> 0; gcc: clean.

The test loads the REAL object and globalises the static symbol with objcopy rather than re-typing the
function, so what is measured is the shipped code.

Usage: python tests/test_canon_serialize_sorted_parity.py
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
    {"b": 1, "a": 2, "c": [1, 2, 3]},
    {"z": {"y": {"x": []}}},
    {"s": "plain string"},
    {"n": None}, {"t": True}, {"f": False},
    {"mixed": [{"b": 1, "a": "x"}, []]},
    {}, [],
    {"esc": 'a"b\\c\nd\te'},
    {"deep": {"d1": {"d2": {"d3": [1, {"z": 0, "a": 1}]}}}},
    {"num": 3.5, "neg": -2, "zero": 0},
    {"lo": [1, 2], "hi": [3]},
    {f"k{i}": i for i in range(40)},              # capacity growth, many keys
    list(range(200)),                             # capacity growth, many elements
    {"a" * 30: "v" * 40, "b": list(range(60))},   # long key/value plus growth
    {"x": {"y": {"w": {"v": {"u": {"t": 1}}}}}},
]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
/* link stubs: this object also pulls in the conversation loop */
void run_conversation(void) {}
void reconstruct_static_prefix(void) {}
void gw_agent_cache_get(void) {}
void *g_gw = 0;
char *canon_serialize_sorted(const json_t *node);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t r = fread(b, 1, (size_t)n, f); b[r] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *j = json_parse(in, NULL); if (!j) return 5;
    char *o = canon_serialize_sorted(j); if (!o) return 6;
    fwrite(o, 1, strlen(o), stdout); free(o); json_free(j);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "conversation_loop_ports.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/agent/conversation_loop_ports.c first", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "clp_glob.o")
    shutil.copyfile(obj, glob)
    r = subprocess.run([OBJCOPY, "--globalize-symbol=canon_serialize_sorted", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "cld_drv.c")
    exe = os.path.join(bindir, "cld_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    b = subprocess.run([CC, src, glob, os.path.join(REPO, "lib", "libjson", "json.c"),
                        "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
                        "-I", os.path.join(REPO, "lib", "libjson"), "-D_GNU_SOURCE", "-o", exe],
                       capture_output=True, text=True)
    if b.returncode != 0:
        print(b.stderr[-1200:], file=sys.stderr)
        return 2

    casefile = os.path.join(bindir, "cld_in.json")
    mismatches = 0
    for case in CASES:
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(case))
        p = subprocess.run([exe, casefile], capture_output=True)
        want = json.dumps(case, sort_keys=True, separators=(",", ":"))
        if p.returncode != 0:
            mismatches += 1
            print(f"CRASH rc={hex(p.returncode & 0xFFFFFFFF)} for {str(case)[:70]}")
            continue
        got = p.stdout.decode("utf-8", "replace")
        if got != want:
            mismatches += 1
            print(f"DIFF in={want[:70]}\n  C ={got[:70]!r}")
    print(f"canon_serialize_sorted parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
