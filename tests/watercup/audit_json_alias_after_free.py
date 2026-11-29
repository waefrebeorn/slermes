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

FUNC_RE = re.compile(r"^[A-Za-z_][\w \t]*\**\s*([A-Za-z_]\w*)\s*\([^;{)]*\)\s*\{\s*$", re.M)
# any char* binding; the RHS is searched for the node name, which covers jstr(...), json_get_str(...), sval(...),
# json_obj_get(node,"k"), and `?: ""` chains alike -- the old version only matched two helper spellings.
BIND_RE = re.compile(r"(?:const\s+)?char\s*\*\s*(\w+)\s*=\s*([^;]{0,220});")
FREE_RE = re.compile(r"json_free\s*\(\s*(?:\(json_t\s*\*\)\s*)?(\w+)\s*\)")
# A binding is only a BORROW when the right-hand side hands back a pointer into the node. `strdup`, `_copy`,
# `_take`, `malloc` and friends own their bytes and are not defects at all -- without this filter the scan reports
# 1,191 rows, nearly all of them copies.
BORROW_HINT = re.compile(r"(?:_str\b|_jstr\b|_s\b|sval\b|json_get_str\b|json_string_value\b|_dget_str\b|_str_or\b|"
                         r"json_str\b|_py_str\b|json_get\s*\(|json_obj_get\s*\()")
OWNED_HINT = re.compile(r"(?:strdup|_dup\b|_copy\b|_take\b|malloc|calloc|_sb_take|_fmt|_xasprintf|_sprintf|"
                        r"xfmt|_strip\b|_replace_all|_py_str\b|json_string\s*\()")



def functions(text):
    """Yield (name, offset, body) for top-level-looking function definitions."""
    marks = list(FUNC_RE.finditer(text))
    for i, m in enumerate(marks):
        end = marks[i + 1].start() if i + 1 < len(marks) else len(text)
        yield m.group(1), m.start(), text[m.start():end]



def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--limit", type=int, default=0, help="also print the first N hits with the offending use")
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
            for name, base, body in functions(text):
                frees = [(m.group(1), m.start()) for m in FREE_RE.finditer(body)]
                if not frees:
                    continue
                binds = [(m.group(1), m.group(2), m.start()) for m in BIND_RE.finditer(body)]
                for node, free_at in frees:
                    aliases = [a for a, rhs, at in binds
                               if at < free_at and re.search(r"\b%s\b" % re.escape(node), rhs)
                               and BORROW_HINT.search(rhs) and not OWNED_HINT.search(rhs)]
                    if not aliases:
                        continue
                    # Only a use in the WINDOW THAT RUNS is a bug: a free on an early-return path cannot be
                    # followed by a use, because the function leaves. Cut the window at the next return/goto.
                    window = body[free_at:free_at + 600]
                    cut = re.search(r"\b(?:return|goto|continue|break)\b", window)
                    if cut:
                        window = window[:cut.start()]
                    for alias in aliases:
                        if not re.search(r"\b%s\b" % re.escape(alias), window):
                            continue
                        line = text[: base + free_at].count("\n") + 1
                        hits.append({
                            "file": os.path.relpath(path, REPO).replace("\\", "/"),
                            "func": name,
                            "alias": alias,
                            "node": node,
                            "free_line": line,
                            "use": window[:120].strip().replace("\n", " "),
                        })

    # one row per (file, func, alias): a function that frees the same node twice is one thing to read
    seen, uniq = set(), []
    for h in hits:
        key = (h["file"], h["func"], h["alias"])
        if key in seen:
            continue
        seen.add(key)
        uniq.append(h)

    print(f"borrow-then-free candidates: {len(uniq)}")
    by_file = {}
    for h in uniq:
        by_file.setdefault(h["file"], []).append(h)
    for f in sorted(by_file):
        print(f"  {f}: {len(by_file[f])}  " + ", ".join(sorted({x['func'] for x in by_file[f]})[:4]))
    if args.limit:
        print("\nfirst %d:" % args.limit)
        for h in uniq[: args.limit]:
            print(f"  {h['file']}:{h['free_line']} {h['func']}  alias={h['alias']} node={h['node']}")
            print(f"      use: {h['use'][:110]}")
    if args.write:
        out = os.path.join(REPO, ".testbin", "json_alias_after_free.json")
        with open(out, "w", encoding="utf-8", newline="\n") as fh:
            json.dump(uniq, fh, indent=1)
        print(f"written {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
