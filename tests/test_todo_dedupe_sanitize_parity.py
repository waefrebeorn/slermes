#!/usr/bin/env python3
"""Behavioural parity test: todo _dedupe_by_id and _sanitize_parents vs LIVE Python.

Two separate defects:

  DEDUPE kept the WRONG copy. Python records the LAST index per key and returns those indices sorted:
      key = str(item.get("id","")).strip(); last_index[key or "?"] = i
      return [todos[i] for i in sorted(last_index.values())]
  so for [a, b, a] it answers [b, a] -- the fresh copy wins and moves to where it last appeared. The C
  kept the FIRST occurrence and never trimmed, so it answered [a, b]: stale copy retained, new one
  dropped. The ''.strip() also matters: " a" and "a " are the SAME id in Python, and an empty id becomes
  "?" so all blank-id items collapse into one.

  SANITIZE_PARENTS did not exist in the C at all. Python drops parent refs to ids that are not present,
  then breaks cycles by cutting at the node the walk RETURNS TO (not at the starting item -- an item may
  hang below a cycle and legitimately keep its link). Without it, a todo list with a dangling parent or a
  cycle would reach the recursive render and walk until the depth cap.

Usage: python tests/test_todo_dedupe_sanitize_parity.py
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


def item(i: str, parent: str | None = None) -> dict:
    d = {"id": i, "content": "c" + i, "status": "pending"}
    if parent is not None:
        d["parent"] = parent
    return d


DEDUPE = [
    [item("a"), item("b"), item("a")],                 # last wins: [b, a]
    [item("a"), item("a"), item("a")],                 # one survives, in its last position
    [item(" a"), item("a ")],                          # keys are stripped: collapse
    [item(""), item("")],                              # empty key -> "?", all collapse
    [],
    [item("a"), item("b"), item("c")],
    [item("a"), item("b"), item("a"), item("c"), item("b")],
]

SANITIZE = [
    [item("a", parent="ghost")],                                        # dangling -> root
    [item("a", parent="b"), item("b", parent="a")],                     # 2-cycle
    [item("a", parent="b"), item("b", parent="c"), item("c", parent="a")],  # 3-cycle
    [item("a", parent="a")],                                            # self-cycle
    [item("a", parent="b"), item("b", parent="a"), item("c", parent="a")],  # c hangs BELOW the cycle
    [item("a"), item("b", parent="a")],                                 # valid tree: untouched
]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void hermes_log(int level, const char *module, const char *fmt, ...) {
    (void)level; (void)module; (void)fmt;
}
int todo_tool_set_items(const char *json);
int todo_tool_dedupe_store(void);
int todo_tool_sanitize_parents(void);
char *todo_tool_items_json(void);
char *todo_tool_items_parents_json(void);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    if (todo_tool_set_items(argv[2]) < 0) return 3;
    char *out;
    if (strcmp(argv[1], "sanitize") == 0) { todo_tool_sanitize_parents(); out = todo_tool_items_parents_json(); }
    else { todo_tool_dedupe_store(); out = todo_tool_items_json(); }
    printf("%s", out ? out : "null");
    return 0;
}
"""

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from tools.todo_tool import TodoStore
d, s = json.load(sys.stdin)
out = {"dedupe": [[x["id"] for x in TodoStore._dedupe_by_id(list(c))] for c in d], "sanitize": []}
for c in s:
    items = [dict(x) for x in c]
    TodoStore._sanitize_parents(items)
    out["sanitize"].append([{"id": x["id"], "parent": x.get("parent")} for x in items])
print(json.dumps(out))
'''


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    src = os.path.join(bindir, "tdd_drv.c")
    exe = os.path.join(bindir, "tdd_drv.exe")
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

    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps([DEDUPE, SANITIZE]),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-1000:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    mismatches = 0
    for case, want in zip(DEDUPE, expected["dedupe"]):
        got = json.loads(subprocess.run([exe, "dedupe", json.dumps(case)],
                                        capture_output=True, text=True).stdout or "[]")
        if got != want:
            mismatches += 1
            print(f"DEDUPE MISMATCH ids={[x['id'] for x in case]}\n  C ={got}\n  PY={want}")
    for case, want in zip(SANITIZE, expected["sanitize"]):
        got = json.loads(subprocess.run([exe, "sanitize", json.dumps(case)],
                                        capture_output=True, text=True).stdout or "[]")
        if got != want:
            mismatches += 1
            print(f"SANITIZE MISMATCH {[(x['id'], x.get('parent')) for x in case]}\n  C ={got}\n  PY={want}")

    total = len(DEDUPE) + len(SANITIZE)
    print(f"todo dedupe+sanitize parity: {total} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
