#!/usr/bin/env python3
"""Behavioural parity test: tdt_normalize_order (and the store behind it) vs Python _normalize_order.

What was wrong, in order of severity:

  1. THE STORE WAS NEVER POPULATED. tools/todo_tool.c declared `static TodoItem *_items = NULL` and
     `static int _item_count = 0` and nothing ever assigned either -- no parse, no setter anywhere in
     src/. So has_items() always said false, format_for_injection() always returned NULL, and
     _normalize_order() always fell out of its empty guard. The port's only observable was "empty".
     This test drives the new todo_tool_set_items() JSON entry point and reads the order back through
     todo_tool_items_json().
  2. NO PARENT FIELD. Python returns the list UNTOUCHED when any item has a "parent" -- lifting a step
     would tear a subtask from its siblings. TodoItem had no such field, so the rule was inexpressible.

The reorder arithmetic itself was already right: shifting [pending_index, active_index) right by one and
placing active at pending_index is equivalent to Python's insert(statuses.index("pending"),
pop(active_index)).

Discrimination is two-sided on purpose: case "pending + in_progress (no parent)" MUST reorder, and the
same case WITH a parent MUST NOT. Both are in the set, so a guard stuck permanently on or off fails here.

Usage: python tests/test_todo_normalize_order_parity.py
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
    d = {"id": i, "content": i, "status": status}
    if parent is not None:
        d["parent"] = parent
    return d


CASES = [
    # deep copy per case: the harness serialises them
    [item("a", "pending"), item("b", "in_progress")],                                    # must reorder
    [item("a", "completed"), item("b", "pending"), item("c", "in_progress")],
    [item("a", "completed"), item("b", "in_progress")],                                  # no pending before: unchanged
    [item("a", "in_progress"), item("b", "pending")],                                    # active first: unchanged
    [item("a", "pending"), item("b", "pending"), item("c", "in_progress")],              # first pending wins
    [item("a", "pending"), item("b", "pending"), item("c", "in_progress"), item("d", "completed")],
    [item("a", "pending"), item("b", "in_progress", parent="a")],                        # parent: MUST NOT reorder
    [item("a", "pending"), item("b", "in_progress", parent=None)],                       # no parent: MUST reorder
    [item("a", "cancelled"), item("b", "pending"), item("c", "in_progress"), item("d", "pending")],
    [item("a", "in_progress")],
    [],                                                                                  # empty store
]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
/* logging stub: the store stays small and well-formed on these inputs */
void hermes_log(int level, const char *module, const char *fmt, ...) {
    (void)level; (void)module; (void)fmt;
}
int todo_tool_set_items(const char *json);
void tdt_normalize_order(void);
char *todo_tool_items_json(void);
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    if (todo_tool_set_items(argv[1]) < 0) return 3;
    tdt_normalize_order();
    char *out = todo_tool_items_json();
    printf("%s", out ? out : "null");
    return 0;
}
"""

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from tools.todo_tool import TodoStore
cases = json.load(sys.stdin)
print(json.dumps([[i["id"] for i in TodoStore._normalize_order(c)] for c in cases]))
'''


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    src = os.path.join(bindir, "tdt_drv.c")
    exe = os.path.join(bindir, "tdt_drv.exe")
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
        got = subprocess.run([exe, json.dumps(case)], capture_output=True, text=True)
        if got.returncode != 0:
            mismatches += 1
            print(f"CRASH rc={got.returncode} for {case}")
            continue
        order = json.loads(got.stdout)
        if order != want:
            mismatches += 1
            print("MISMATCH statuses=%s parents=%s\n  C =%s\n  PY=%s"
                  % ([x["status"] for x in case], [x.get("parent") for x in case], order, want))
    print(f"todo _normalize_order parity: {len(CASES)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
