#!/usr/bin/env python3
"""Behavioural parity test: todo _cap_content and _validate vs LIVE Python.

_cap_content was measured in BYTES, Python measures CODE POINTS:
    if len(content) > MAX_TODO_CONTENT_CHARS:            # 4000
        return content[:4000 - len(_TRUNCATION_MARKER)] + _TRUNCATION_MARKER
_TRUNCATION_MARKER is "\u2026 [truncated]" -- 13 characters, but 15 BYTES in UTF-8, because the
ellipsis is 3 bytes. The old body used strlen() for both the comparison and the marker length, so:
  * plain ASCII was cut two characters early (3985 kept where Python keeps 3987) -- the truncation
    point itself disagreed;
  * non-ASCII was cut at a byte boundary, which can split a multi-byte sequence and put invalid UTF-8
    into a model prompt.
This test therefore drives content through a FILE in UTF-8 and compares bytes: argv mangles non-ASCII
on Windows, which would hide exactly the class of bug being tested.

_validate did not exist in the C at all. Python: non-dict -> {id:"?", content:"(invalid item)",
status:"pending"}; id = strip() or "?"; EMPTY content is a ValueError, not a default; status is
strip().lower() with unknown -> "pending"; content goes through _cap_content; parent is stripped and
kept only when non-empty AND different from the item's own id (an item naming itself parent would
otherwise be its own child in the render tree).

Usage: python tests/test_todo_cap_validate_parity.py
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

CAP = [
    "a" * 3999, "a" * 4000, "a" * 4001, "a" * 5000,
    "\u00e9" * 4001,          # 2-byte chars: byte-counting truncates at the wrong place
    "\u00e9" * 3990,          # under the limit in CHARS, over it in BYTES
    "hello", "",
    "\u2026" * 4005,          # 3-byte chars
    "a" * 3987, "a" * 3988,   # exactly at / one past the keep boundary
]

VALIDATE = [
    {"id": "a", "content": "do it"},
    {"id": " a ", "content": "  spaced  "},          # both stripped
    {"id": "", "content": "x"},                       # id -> "?"
    {"content": "no id"},
    {"id": "a", "content": "   "},                    # whitespace-only -> ERROR
    {"id": "a"},                                      # missing content -> ERROR
    {"id": "a", "content": "x", "status": " In_Progress "},   # strip + lower -> in_progress
    {"id": "a", "content": "x", "status": "weird"},           # unknown -> pending
    {"id": "a", "content": "x", "parent": "a"},               # SELF-parent dropped
    {"id": "a", "content": "x", "parent": " p "},             # parent stripped, kept
    {"id": "a", "content": "x", "status": "COMPLETED"},
    {"id": "a", "content": "y" * 4005},                       # capped inside validate
    7, "str", [1, 2],                                         # non-dicts -> placeholder
    {"id": "a", "content": "x", "status": None},
]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void hermes_log(int level, const char *module, const char *fmt, ...) {
    (void)level; (void)module; (void)fmt;
}
char *todo_tool__cap_content(const char *content);
char *todo_tool__validate(const char *json_item, char **error_out);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); if (!b) { fclose(f); return NULL; }
    size_t r = fread(b, 1, (size_t)n, f); b[r] = '\0'; fclose(f); return b;
}
/* "\x01ERR" would be a bug: \x swallows E as a hex digit and yields 0x1E. Use a 3-digit octal escape. */
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    char *in = slurp(argv[2]); if (!in) return 4;
    if (strcmp(argv[1], "cap") == 0) {
        char *o = todo_tool__cap_content(in);
        if (o) { fwrite(o, 1, strlen(o), stdout); free(o); }
        return 0;
    }
    char *err = NULL;
    char *o = todo_tool__validate(in, &err);
    if (!o) { printf("\001ERR %s", err ? err : ""); free(err); return 0; }
    fwrite(o, 1, strlen(o), stdout); free(o);
    return 0;
}
"""

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from tools.todo_tool import TodoStore
cap, val = json.load(sys.stdin)
out = {"cap": [TodoStore._cap_content(c) for c in cap], "val": []}
for v in val:
    try:
        out["val"].append({"ok": TodoStore._validate(v)})
    except Exception as e:
        out["val"].append({"err": str(e)})
print(json.dumps(out))
'''


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    src = os.path.join(bindir, "tv_drv.c")
    exe = os.path.join(bindir, "tv_drv.exe")
    casefile = os.path.join(bindir, "case_in.txt")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    obj = os.path.join(REPO, "src", "tools", "todo_tool.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/tools/todo_tool.c first", file=sys.stderr)
        return 2
    r = subprocess.run([CC, src, obj, os.path.join(REPO, "lib", "libjson", "json.c"),
                        "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
                        "-I", os.path.join(REPO, "lib", "libjson"), "-D_GNU_SOURCE", "-o", exe],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-1200:], file=sys.stderr)
        return 2

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps([CAP, VALIDATE]),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-1000:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    def run(mode: str, text: str) -> str:
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(text)
        return subprocess.run([exe, mode, casefile], capture_output=True).stdout.decode("utf-8", "replace")

    mismatches = 0
    for case, want in zip(CAP, expected["cap"]):
        got = run("cap", case)
        if got != want:
            mismatches += 1
            print(f"CAP MISMATCH chars={len(case)}: C={len(got)} chars, PY={len(want)} chars")
    for case, want in zip(VALIDATE, expected["val"]):
        raw = run("val", json.dumps(case))
        if raw.startswith("\x01ERR "):
            got = {"err": raw[5:]}
        elif raw.strip():
            got = {"ok": json.loads(raw)}
        else:
            got = {"EMPTY": True}
        if got != want:
            mismatches += 1
            print(f"VALIDATE MISMATCH {str(case)[:60]}\n  C ={got}\n  PY={want}")

    total = len(CAP) + len(VALIDATE)
    print(f"todo cap_content+validate parity: {total} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
