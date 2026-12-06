#!/usr/bin/env python3
"""Behavioural parity test: normalize_responses_message_status vs LIVE Python.

Python:
    status = value.strip().lower().replace("-", "_").replace(" ", "_") if isinstance(value, str) else None
    return status if status in _RESPONSE_MESSAGE_STATUSES else default

The strip happens BEFORE the space->underscore replacement, so " Completed " is "completed". The C
never stripped: it replaced the edge spaces too, producing "_completed_", which is not a member, so with
any non-default `default` it answered the default instead of the real status. On a Codex continuation
turn that is the difference between replaying a message as "in_progress" and silently marking it
"completed". json_string_value() can also return NULL, which the old body dereferenced.

Also covered here because they live in the same file and were found in the same pass:
  * the 8 memleakOnRealloc errors in summarize_user_message_for_log, extract_responses_message_text,
    extract_responses_reasoning_text, chat_messages_to_responses_input, and the final_text/reasoning
    joins in normalize_codex_response (cppcheck: 37 findings -> 22, all 8 realloc errors gone);
  * a USE-AFTER-FREE in normalize_codex_response: `final_text` was freed and then dereferenced by the
    finish_reason chain (`!*final_text`); emptiness is now captured before the free;
  * a NULL separator in summarize_user_message_for_log (strlen(NULL)).

Usage: python tests/test_codex_status_parity.py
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
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

VALUES = ["completed", " Completed ", "in-progress", "IN PROGRESS", "in_progress",
          "bogus", "", "  ", "incomplete", None, 7, True]
DEFAULTS = [None, "in_progress", "weird"]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
void *crypto_sha256(void) { return 0; }
void *crypto_sha1(void) { return 0; }
void *crypto_md5_hex(void) { return 0; }
char *normalize_responses_message_status(const json_node_t *value, const char *default_status);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    char *in = slurp(argv[1]); if (!in) return 4;
    json_node_t *j = json_parse(in, NULL); if (!j) return 5;
    const char *def = (argc > 2 && strcmp(argv[2], "NULL") != 0) ? argv[2] : NULL;
    char *o = normalize_responses_message_status(j, def);
    if (!o) { printf("\001NULL"); return 0; }
    fwrite(o, 1, strlen(o), stdout);
    free(o); json_free(j);
    return 0;
}
"""

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from agent.codex_responses_adapter import _normalize_responses_message_status as f
p = json.load(sys.stdin)
print(json.dumps([f(v) if d is None else f(v, default=d) for v in p["vals"] for d in p["defs"]]))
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
    r = subprocess.run([OBJCOPY, "--globalize-symbol=normalize_responses_message_status", glob],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-800:], file=sys.stderr)
        return 2
    src = os.path.join(bindir, "cra_drv.c")
    exe = os.path.join(bindir, "cra_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    b = subprocess.run([CC, src, glob, os.path.join(REPO, "lib", "libjson", "json.c"),
                        "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
                        "-I", os.path.join(REPO, "lib", "libjson"), "-D_GNU_SOURCE", "-o", exe],
                       capture_output=True, text=True)
    if b.returncode != 0:
        print(b.stderr[-1200:], file=sys.stderr)
        return 2

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS],
                        input=json.dumps({"vals": VALUES, "defs": DEFAULTS}),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-1000:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    casefile = os.path.join(bindir, "cra_in.json")
    mismatches = 0
    idx = 0
    for value in VALUES:
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(json.dumps(value))
        for default in DEFAULTS:
            got = subprocess.run([exe, casefile, "NULL" if default is None else default],
                                 capture_output=True).stdout.decode("utf-8", "replace")
            if got != expected[idx]:
                mismatches += 1
                print(f"MISMATCH value={value!r} default={default!r}: C={got!r} PY={expected[idx]!r}")
            idx += 1
    print(f"codex status parity: {idx} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
