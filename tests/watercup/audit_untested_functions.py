#!/usr/bin/env python3
"""audit_untested_functions.py -- ported functions the harness never calls.

Mutation testing found this the hard way: chat_completion_helpers_flow has 206 cases and 204 distinct inputs, its oracle is
green, and four mutants in `cch_flow_call_retry_loop` all survived. The reason is that the harness never calls it. The
fixture covers twenty-seven small predicates and simply omits the retry loop -- about a hundred lines of ported code that
no case touches and that every coarser measure calls "done".

The tell is static. Port files mark each ported function with `/* PoP: <symbol> @ <python path> */`. A symbol that appears
in the port source and never in the harness cannot be reached by any recorded case.

    audit_untested_functions.py [--show N] [--limit N]
"""
from __future__ import annotations

import os
import re
import sys

REPO = r"C:\Users\eman5\slermes"
TESTS = os.path.join(REPO, "tests")
FIX = os.path.join(TESTS, "fixtures")


def source_index() -> dict[str, str]:
    idx: dict[str, str] = {}
    for base in ("src", "lib"):
        for root, _dirs, files in os.walk(os.path.join(REPO, base)):
            for f in files:
                if f.endswith(".c"):
                    idx.setdefault(f, os.path.join(root, f))
    return idx


def _function_bodies(text: str) -> dict[str, str]:
    """symbol -> the text of its definition, roughly. Enough to walk "does A mention B" over a C file."""
    out: dict[str, str] = {}
    hits = [(m.start(), m.group(1)) for m in
            re.finditer(r"^[A-Za-z_][\w \*]*?\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*\{", text, re.M)]
    for i, (pos, name) in enumerate(hits):
        end = hits[i + 1][0] if i + 1 < len(hits) else len(text)
        out[name] = text[pos:end]
    return out


def main() -> int:
    args = sys.argv[1:]
    show, limit = 20, 0
    for i, a in enumerate(args):
        if a == "--show" and i + 1 < len(args):
            show = int(args[i + 1])
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
    idx = source_index()
    areas = sorted(x[len("t_port_"):-2] for x in os.listdir(TESTS)
                   if x.startswith("t_port_") and x.endswith(".c"))
    if limit:
        areas = areas[:limit]
    # Group by PORT FILE, not by harness. Several harnesses (tail_revive1..4, update_cmd_*) each include the same port
    # file and cover a different slice of it, so comparing one harness against the whole file flags a hundred functions
    # its siblings test perfectly well. The question is which functions no harness anywhere calls.
    by_src: dict[str, list[str]] = {}
    for area in areas:
        harness_path = os.path.join(TESTS, "t_port_" + area + ".c")
        try:
            harness = open(harness_path, encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        for m in re.finditer(r'#\s*include\s+"([^"]+\.c)"', harness):
            p = idx.get(os.path.basename(m.group(1)))
            if p and not os.path.basename(p).startswith("t_port"):
                by_src.setdefault(p, []).append(harness)
    rows = []
    for src, harnesses in by_src.items():
        blob = "\n".join(harnesses)
        try:
            text = open(src, encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        pops = []
        for m in re.finditer(r"/\*\s*PoP:\s*([A-Za-z_]\w*)\s*@", text):
            if m.group(1) not in pops:
                pops.append(m.group(1))
        if not pops:
            continue
        # Reachability, not name matching. A dispatcher-style port exposes ONE entry point (`kpa2_run(io, func, in)`)
        # and routes internally, so demanding that the harness name each function called 78 of 78 "untested" in a file
        # whose every function is reachable through the single entry the harness does call.
        bodies = _function_bodies(text)
        # Entry points are whatever the harness names that the file DEFINES -- `kpa2_run` is the dispatcher and carries
        # no PoP comment, so an entry list built from PoP symbols was empty and the whole file looked unreachable.
        entry = [f for f in bodies if re.search(r"\b" + re.escape(f) + r"\b", blob)]
        reach, frontier = set(entry), list(entry)
        while frontier:
            fn = frontier.pop()
            for other in list(bodies):
                if other in reach:
                    continue
                if re.search(r"\b" + re.escape(other) + r"\b", bodies.get(fn, "")):
                    reach.add(other)
                    frontier.append(other)
        missing = [p for p in pops if p not in reach]
        if missing:
            rows.append((len(harnesses), os.path.basename(src), missing, len(pops)))
    rows.sort(key=lambda r: -len(r[2]))
    for n_h, src, missing, n_pop in rows[:show]:
        print(f"{src:44s} {len(missing):3d} of {n_pop:3d} ported function(s) called by none of its {n_h} harness(es)")
        print(f"    {', '.join(missing[:6])}")
    total = sum(len(r[2]) for r in rows)
    print(f"\n{len(rows)} area(s), {total} ported function(s) with no case at all "
          f"(of {len(areas)} harnesses scanned)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
