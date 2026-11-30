#!/usr/bin/env python3
"""audit_links_product.py -- gated functions that never reach the shipped binary.

A port can be perfectly gated (2,504 areas, every one green) and still be dead in the product: nothing calls it, the
linker drops it, or the object it lives in is not on the `slermes` link line. That is the difference between "the port is
correct" and "the port is shipped", and only the binary can answer it.

Method: extract the identifier set of slermes.exe once, then ask whether each gated function name appears in it. A name
that is absent cannot be called by anything in the product.

Caveat, and it is why this reports rather than fails: a `static` function that the compiler inlined has no name in the
binary even though its code is there. Those show up as absent too, so treat a hit as proof of shipping and a miss as a
question to answer -- not as a defect.

Read-only. `--limit N` prints only the first N.
"""
from __future__ import annotations

import glob
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EXE = os.path.join(REPO, "slermes.exe")
FIXTURES = os.path.join(REPO, "tests", "fixtures")
WORD = re.compile(rb"[A-Za-z_][A-Za-z0-9_]{5,}")


def main() -> int:
    limit = None
    args = sys.argv[1:]
    for i, a in enumerate(args):
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
    if not os.path.isfile(EXE):
        print("no slermes.exe -- build it first (make -j8 slermes)")
        return 2
    with open(EXE, "rb") as fh:
        names = set(WORD.findall(fh.read()))
    # A ported python `_normalize_git_bash_path` is C `wo_normalize_git_bash_path`: the port prefixes, the python name is
    # the SUFFIX. Matching the bare name therefore reported 769 areas "absent" that were shipped all along.
    suffixes = set()
    for n in names:
        b = n
        for cut in range(0, min(len(b), 24)):
            suffixes.add(b[cut:].lstrip(b"_"))
    print(f"identifiers in slermes.exe: {len(names)}")

    missing, present, no_fn = [], 0, 0
    for fx in sorted(glob.glob(os.path.join(FIXTURES, "*.jsonl"))):
        area = os.path.basename(fx)[:-6]
        fns = set()
        try:
            with open(fx, encoding="utf-8", errors="replace") as fh:
                for line in fh.read().split("\n")[:400]:
                    line = line.strip()
                    if not line:
                        continue
                    try:
                        rec = json.loads(line)
                    except ValueError:
                        continue
                    for key in ("fn", "func", "function", "method"):
                        v = rec.get(key)
                        if isinstance(v, str) and v:
                            fns.add(v.split(".")[-1])
        except OSError:
            continue
        if not fns:
            no_fn += 1
            continue
        if any(f.lstrip("_").encode() in suffixes for f in fns):
            present += 1
        else:
            missing.append((area, sorted(fns)[:3]))

    missing.sort()
    show = missing[:limit] if limit else missing
    for area, fns in show:
        print(f"NOT IN BINARY  {area:46s} {', '.join(fns)}")
    print(f"\n{present} area(s) name at least one function the product ships")
    print(f"{len(missing)} area(s) name functions absent from slermes.exe")
    print(f"{no_fn} area(s) name no function at all (constants / table dumps)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
