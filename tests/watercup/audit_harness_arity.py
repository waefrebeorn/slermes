#!/usr/bin/env python3
"""audit_harness_arity.py -- harnesses whose call can never compile.

A generated harness declares the port's real prototype and then calls it with no
arguments:

    extern void ap_load_agent_plugin(const char *root, char *out_json, size_t out_sz);
    ap_load_agent_plugin();

gcc rejects that ("too few arguments"), so the gate is a permanent red with
`mismatches: 0` -- a DEVICE failure that reads like a port divergence in the
census, and re-debugs the same compile error on every wave.

This finds the class statically (no build): parse the `extern` prototype, then
count the arguments at each call site in the harness body. Report only.

    python tests/watercup/audit_harness_arity.py            # totals + list
    python tests/watercup/audit_harness_arity.py --json     # machine-readable
    python tests/watercup/audit_harness_arity.py --limit 40 # cap the listing

Exit 0 always; the numbers are the product. A missing extern declaration is NOT
reported: those harnesses include the project header instead, and the compiler
is the only authority for them.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GATES = os.path.join(HERE, "gates")

DECL = re.compile(r"\bextern\s+[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\(([^;{}]*)\)\s*;")


def _nargs(text):
    t = text.strip()
    if t in ("", "void"):
        return 0
    return t.count(",") + 1


def check(harness_src):
    """(fn, declared_nargs, [call_nargs...]) or None when there is no extern decl."""
    m = DECL.search(harness_src)
    if not m:
        return None
    fn, params = m.group(1), m.group(2)
    need = _nargs(params)
    body = harness_src[:m.start()] + harness_src[m.end():]
    calls = [_nargs(c) for c in re.findall(r"\b" + re.escape(fn) + r"\s*\(([^;]*?)\)", body)]
    return fn, need, calls


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--limit", type=int, default=25)
    ap.add_argument("--prefix", default="port__")
    args = ap.parse_args()

    bad, noextern, ok, never = [], 0, 0, 0
    for name in sorted(os.listdir(GATES)):
        if args.prefix and not name.startswith(args.prefix):
            continue
        path = os.path.join(GATES, name, "harness.c")
        if not os.path.isfile(path):
            continue
        try:
            with open(path, encoding="utf-8", errors="replace") as f:
                src = f.read()
        except OSError:
            continue
        res = check(src)
        if res is None:
            noextern += 1
            continue
        fn, need, calls = res
        if not calls:
            never += 1
            continue
        if need and all(c == 0 for c in calls):
            bad.append({"gate": name, "fn": fn, "needs": need, "calls": calls})
        elif any(c == need for c in calls):
            ok += 1
        # else: arity differs in some other shape; not this class, not counted as ok

    if args.json:
        print(json.dumps({"incompatible_zero_arg_calls": bad, "count": len(bad),
                          "call_matches": ok, "declared_never_called": never,
                          "no_extern_decl": noextern}, indent=1))
        return 0

    print(f"harnesses with an extern decl whose every call passes 0 args: {len(bad)}")
    print(f"  call arity matches the declaration: {ok}")
    print(f"  declared but never called:          {never}")
    print(f"  no extern decl (header-included):   {noextern}")
    for row in bad[:args.limit]:
        print(f"  needs {row['needs']:>2d} args  {row['gate']}  ({row['fn']})")
    if len(bad) > args.limit:
        print(f"  ... {len(bad) - args.limit} more (--limit to show)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
