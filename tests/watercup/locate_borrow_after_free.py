#!/usr/bin/env python3
"""Locate uses of a borrowed json string AFTER the node it points into is freed.

Deliberately narrow, because the naive version was noisy: it reported 55 sites of which nearly all were uses that
happen BEFORE the free, or frees on an early-return path that the use can never follow.

Rules applied:
  * the free must be a STANDALONE statement -- `json_free(x);` with nothing else on the line, so a
    `json_free(x); return ...` or a `y = strdup(z); json_free(x);` cannot be confused for a live use after it;
  * no `return`/`goto`/`break`/`continue` may appear between the free and the use, because those make the use
    unreachable on that path;
  * the use must be a real read of the alias, not a re-assignment to it;
  * only `const char *` declarations count. A `char *x = helper(node)` is an OWNED copy (dp_pystr and friends return
    malloc'd strings), and treating those as borrows produced 12 false positives in display_flow.c alone.

    python tests/watercup/locate_borrow_after_free.py [--write] [file ...]
"""

import argparse
import json
import os
import re
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SRC = os.path.join(REPO, "src")

ASSIGN = re.compile(r"\bconst\s+char\s*\*\s*(\w+)\s*=\s*([^;]+);")
FREE = re.compile(r"^\s*json_free\s*\(\s*(\w+)\s*\)\s*;\s*$")
OUT = re.compile(r"\b(return|goto|break|continue)\b")


def scan(path):
    text = open(path, encoding="utf-8", errors="replace").read()
    lines = text.splitlines()
    found = []
    for i, line in enumerate(lines):
        m = FREE.match(line)
        if not m:
            continue
        node = m.group(1)
        # every alias of `node` declared ABOVE this line in the same function
        aliases = {}
        for k in range(max(0, i - 60), i):
            a = ASSIGN.search(lines[k])
            if not a:
                continue
            alias, rhs = a.group(1), a.group(2)
            if re.search(r"\b%s\b" % re.escape(node), rhs) and not re.search(r"json_(copy|string|dup)", rhs):
                aliases[alias] = k + 1
        if not aliases:
            continue
        for off in range(1, 16):
            if i + off >= len(lines):
                break
            probe = lines[i + off]
            if OUT.search(probe):
                break
            for alias, decl in aliases.items():
                if re.search(r"\b%s\b" % re.escape(alias), probe) and not re.search(
                        r"\b%s\s*=" % re.escape(alias), probe):
                    found.append({"file": os.path.relpath(path, REPO).replace("\\", "/"),
                                  "free_line": i + 1, "node": node, "alias": alias,
                                  "decl_line": decl, "use_line": i + off + 1,
                                  "use": probe.strip()[:140]})
            if found and found[-1]["free_line"] == i + 1:
                break
    return found


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("--write", action="store_true")
    args = ap.parse_args()
    paths = args.files or [os.path.join(r, f) for r, _d, fs in os.walk(SRC) for f in fs if f.endswith(".c")]
    hits = []
    for p in paths:
        hits.extend(scan(p))
    for h in hits:
        print(f"{h['file']}:{h['free_line']} frees {h['node']}; {h['alias']} (declared {h['decl_line']}) used at "
              f"{h['use_line']}: {h['use']}")
    print(f"\n{hits} " if False else f"\n{len(hits)} candidate(s)")
    if args.write:
        out = os.path.join(REPO, ".testbin", "borrow_after_free.json")
        with open(out, "w", encoding="utf-8", newline="\n") as fh:
            json.dump(hits, fh, indent=1)
        print(f"written {out}")


if __name__ == "__main__":
    sys.exit(main())
