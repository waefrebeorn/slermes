#!/usr/bin/env python3
"""Behavioural parity test: todo format_for_injection vs LIVE Python TodoStore.format_for_injection.

Python renders a TREE, not a list:
    children       = {parent_id: [items]}
    render(item, depth, out):
        recurse children into kid_lines first, tracking has_active_kid
        keep = item.status in {pending, in_progress} or has_active_kid
        if keep: emit "  "*depth + "- {marker} {id}. {content} ({status})", then the kid lines
        return keep
    lines = [HEADER]; for root items (no parent): render(root, 0, lines)
    return "\\n".join(lines) if len(lines) > 1 else None

The C used to be a flat loop over active items: parent ignored entirely, no indentation, parents
dropped even when their children were active (so a subtask appeared with no context), and the buffer
sized as active*MAX_CONTENT_LEN. It is now the same recursive render over the populated store, and the
comparison is exact string equality -- whitespace and marker choice are part of the contract because
this text is injected into a model prompt.

Cases chosen for the rules that are easy to get wrong:
  * a COMPLETED parent is kept (with its real [x] marker) when a child is pending -- "keep for context";
  * a completed parent whose children are all completed is dropped, and so are the children;
  * depth indentation at three levels;
  * all-inactive returns None, not the bare header.

Usage: python tests/test_todo_format_for_injection_parity.py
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


def item(i: str, status: str, parent: str | None = None) -> dict:
    d = {"id": i, "content": "task_" + i, "status": status}
    if parent is not None:
        d["parent"] = parent
    return d


CASES = [
    [item("a", "pending"), item("b", "in_progress")],
    [item("a", "completed"), item("b", "cancelled")],                       # nothing active -> None
    [item("p", "pending"), item("k", "in_progress", parent="p")],           # both emitted, child indented
    [item("p", "completed"), item("k", "pending", parent="p")],             # parent KEPT for context
    [item("p", "completed"), item("k", "completed", parent="p")],           # whole branch dropped
    [item("p", "in_progress"), item("k", "completed", parent="p")],         # child dropped, parent stays
    [item("r", "in_progress"), item("a", "pending", parent="r"),
     item("b", "in_progress", parent="a")],                                 # three levels
    [item("r", "in_progress"), item("a", "completed", parent="r"),
     item("b", "completed", parent="a")],
    [],
]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void hermes_log(int level, const char *module, const char *fmt, ...) {
    (void)level; (void)module; (void)fmt;
}
int todo_tool_set_items(const char *json);
char *todo_tool_format_for_injection(void);
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    if (todo_tool_set_items(argv[1]) < 0) return 3;
    char *out = todo_tool_format_for_injection();
    if (!out) { printf("\x01NULL"); return 0; }
    fwrite(out, 1, strlen(out), stdout);
    return 0;
}
"""

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from tools.todo_tool import TodoStore
cases = json.load(sys.stdin)
out = []
for case in cases:
    s = TodoStore()
    s._items = list(case)
    out.append(s.format_for_injection())
print(json.dumps(out))
'''


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    src = os.path.join(bindir, "tfi_drv.c")
    exe = os.path.join(bindir, "tfi_drv.exe")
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

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(CASES),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-1000:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    mismatches = 0
    for case, want in zip(CASES, expected):
        raw = subprocess.run([exe, json.dumps(case)], capture_output=True, text=True).stdout
        got = None if raw.startswith("\x01NULL") else raw
        if got != want:
            mismatches += 1
            print("MISMATCH %s\n--- C ---\n%r\n--- PY ---\n%r"
                  % ([(x["id"], x["status"], x.get("parent")) for x in case], got, want))
    print(f"todo format_for_injection parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
