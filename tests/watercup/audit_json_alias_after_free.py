#!/usr/bin/env python3
"""Find `const char *x = jstr(json_get(node, n))` aliases that are used AFTER `json_free(node)`.

`fo_jstr` (like any <x>_jstr / json_get_str helper) returns a pointer INTO the json_t it read from. Freeing
that node does not invalidate the pointer in any way the compiler or sanitizer will flag on a normal run --
it just starts returning whatever the allocator has since put there. The symptom is not a crash: it is a
gate that is right most of the time.

Measured instance (src/tools/file_operations_flow.c, write_file): `ending` aliased pw's third element, pw was
freed one line later, and the line-ending branch compared `ending` on the following page. The freed block
still said "\\r\\n" about 9 runs in 10, so file_operations_flow graded 0/185 mismatch most runs and 1/185 on
the rest, and it was written off as flaky twice before the aliasing was found.

This is a reading aid, not a proof: it reports the alias sites it can see textually so a human reads those
functions first. Every row needs the C read before anything is changed.

    python tests/watercup/audit_json_alias_after_free.py [--write]
"""

import argparse
import json
import os
import re
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SRC = os.path.join(REPO, "src")

FUNC_RE = re.compile(r"^[A-Za-z_][\w \t]*\**\s*([A-Za-z_]\w*)\s*\([^;{)]*\)\s*\{", re.M)
# const char *name = <anything> jstr(json_get(<node>, <idx>)) -- also json_get_str / _jstr variants
ALIAS_RE = re.compile(
    r"(?:const\s+)?char\s*\*\s*(\w+)\s*=\s*[^;\n]*?(?:jstr|json_get_str)\s*\(\s*json_get\s*\(\s*(\w+)\s*,\s*(\d+)\s*\)")
FREE_RE = r"json_free\s*\(\s*%s\s*\)"


def functions(text):
    """Yield (name, body) for top-level-looking function definitions."""
    marks = list(FUNC_RE.finditer(text))
    for i, m in enumerate(marks):
        end = marks[i + 1].start() if i + 1 < len(marks) else len(text)
        yield m.group(1), text[m.start():end]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--write", action="store_true")
    args = ap.parse_args()

    hits = []
    for root, _dirs, files in os.walk(SRC):
        for fn in files:
            if not fn.endswith(".c"):
                continue
            path = os.path.join(root, fn)
            try:
                text = open(path, encoding="utf-8", errors="replace").read()
            except OSError:
                continue
            for name, body in functions(text):
                for m in ALIAS_RE.finditer(body):
                    alias, node = m.group(1), m.group(2)
                    alias_at = m.start()
                    free = re.search(FREE_RE % re.escape(node), body[alias_at:])
                    if not free:
                        continue
                    free_at = alias_at + free.start()
                    # Only a use in the WINDOW THAT RUNS is a bug: a free on an early-return path cannot be
                    # followed by a use, because the function leaves. Cut the window at the next return/goto.
                    window = body[free_at:free_at + 400]
                    cut = re.search(r"\b(?:return|goto)\b", window)
                    if cut:
                        window = window[:cut.start()]
                    if re.search(r"\b%s\b" % re.escape(alias), window):
                        first_use = re.search(r"\b%s\b" % re.escape(alias), window).group(0)
                        line = text[:text.find(body) + free_at].count("\n") + 1
                        hits.append({
                            "file": os.path.relpath(path, REPO).replace("\\", "/"),
                            "func": name,
                            "alias": alias,
                            "node": node,
                            "free_line": line,
                            "sample": first_use,
                        })

    print(f"alias-then-free candidates: {len(hits)}")
    by_file = {}
    for h in hits:
        by_file.setdefault(h["file"], []).append(h)
    for f in sorted(by_file):
        print(f"  {f}: {len(by_file[f])}  " + ", ".join(sorted({x['func'] for x in by_file[f]})[:4]))
    if args.write:
        out = os.path.join(REPO, ".testbin", "json_alias_after_free.json")
        with open(out, "w", encoding="utf-8", newline="\n") as fh:
            json.dump(hits, fh, indent=1)
        print(f"written {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
