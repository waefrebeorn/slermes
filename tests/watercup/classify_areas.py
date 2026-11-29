#!/usr/bin/env python3
"""Classify every measured area by the STRENGTH of the evidence behind its verdict.

The ledger answers "did it pass?". It does not answer "was it worth anything?". An area that graded
MEASURED_MATCH on one fixture case has the same verdict string as an area that graded on 474 cases, and
a reader of the ledger cannot tell them apart. That is how a green count can rise while real parity does
not move: 72 areas in this tree carry a parity verdict on two cases or fewer.

This script reads only existing artifacts -- it never runs a gate and never rebuilds an object -- so it is
safe to run while the measurement pipeline is writing.

Outputs .testbin/area_classes.json (one record per area) and a summary on stdout.

Tiers are deliberately blunt. They are not a quality score; they are a triage order for where to spend the
next hour. STRENGTH is derived from case count because case count is the only lever the fixture itself
records; whether those cases exercise the interesting branches is a separate question that mutation
probing answers, and this script reports which areas have had no mutation probe at all.
"""

import json
import os
import re
import collections

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
TESTS = os.path.join(REPO, "tests")
FIXTURES = os.path.join(TESTS, "fixtures")
LEDGER = os.path.join(REPO, ".testbin", "ledger.jsonl")
OUT = os.path.join(REPO, ".testbin", "area_classes.json")
POP = os.path.join(TESTS, "watercup", "pop_index.json")

T_THIN, T_NORMAL, T_DEEP = 3, 6, 50


def strength(cases):
    if cases <= 2:
        return "TRIVIAL"
    if cases < T_NORMAL:
        return "THIN"
    if cases < T_DEEP:
        return "NORMAL"
    return "DEEP"


def main():
    last = {}
    history = collections.Counter()
    flips = collections.Counter()
    if os.path.isfile(LEDGER):
        for line in open(LEDGER, encoding="utf-8", errors="replace"):
            line = line.strip()
            if not line:
                continue
            try:
                rec = json.loads(line)
            except ValueError:
                continue
            area = rec.get("area")
            if not area:
                continue
            prev = last.get(area)
            if prev is not None and prev.get("verdict") != rec.get("verdict"):
                flips[area] += 1
            last[area] = rec
            history[area] += 1

    fixtures = {}
    for fn in os.listdir(FIXTURES):
        if fn.endswith(".jsonl"):
            fixtures[fn[:-6]] = os.path.join(FIXTURES, fn)

    oracles = {f[7:-3] for f in os.listdir(TESTS) if f.startswith("oracle_") and f.endswith(".py")}
    harnesses = {f[7:-2] for f in os.listdir(TESTS) if f.startswith("t_port_") and f.endswith(".c")}

    probes = collections.Counter()
    probe_dir = os.path.join(TESTS, "watercup", "gates")
    if os.path.isdir(probe_dir):
        for fn in os.listdir(probe_dir):
            if fn.endswith(".json"):
                probes[fn[:-5]] += 1

    rows = []
    for area in sorted(set(fixtures) | set(last)):
        rec = last.get(area, {})
        cases = rec.get("cases")
        if cases is None:
            # no verdict yet: count the fixture's cases so the row still says how much evidence exists
            p = fixtures.get(area)
            cases = 0
            if p:
                cases = sum(1 for l in open(p, encoding="utf-8", errors="replace") if l.strip())
        # A constants gate asserts a literal table ({"func":"constants","out":{...}}): one dict compare, no
        # behaviour. 72 of the 2,075 MEASURED_MATCH verdicts are these, and counting them as parity is the
        # same lie as counting a PoP annotation. They get their own kind so the green total can be read honestly.
        kind = "BEHAVIOUR"
        if area in fixtures:
            try:
                with open(fixtures[area], encoding="utf-8", errors="replace") as fh:
                    first = fh.readline()
                if json.loads(first).get("func") == "constants":
                    kind = "CONSTANTS"
            except (ValueError, OSError):
                kind = "UNREADABLE"
        reasons = []
        if area not in fixtures:
            reasons.append("no fixture")
        if area not in oracles:
            reasons.append("no oracle")
        if area not in harnesses:
            reasons.append("no harness")
        if not rec:
            reasons.append("unmeasured")
        rows.append({
            "area": area,
            "verdict": rec.get("verdict", "UNMEASURED"),
            "kind": kind,
            "cases": cases,
            "strength": strength(cases),
            "mismatches": rec.get("mismatches"),
            "runs": history.get(area, 0),
            "verdict_flips": flips.get(area, 0),
            "mutated": area in probes,
            "reasons": reasons,
        })

    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(rows, fh, indent=1, sort_keys=True)

    print(f"areas: {len(rows)}  written {OUT}")
    print("verdicts:", dict(collections.Counter(r["verdict"] for r in rows)))
    print("strength:", dict(collections.Counter(r["strength"] for r in rows)))
    print("kind:", dict(collections.Counter(r["kind"] for r in rows)))
    behavioural = sum(1 for r in rows if r["kind"] == "BEHAVIOUR" and r["verdict"] == "MEASURED_MATCH")
    constants = sum(1 for r in rows if r["kind"] == "CONSTANTS" and r["verdict"] == "MEASURED_MATCH")
    print(f"BEHAVIOURAL parity: {behavioural}   constants-table matches: {constants}")
    print("flipped verdict at least once:", sum(1 for r in rows if r["verdict_flips"]))
    print("never mutated:", sum(1 for r in rows if not r["mutated"]))
    bad = [r for r in rows if r["reasons"]]
    print("structurally unmeasurable:", len(bad), dict(collections.Counter(x for r in bad for x in r["reasons"])))
    thin = [r["area"] for r in rows if r["strength"] == "TRIVIAL" and r["verdict"] == "MEASURED_MATCH"]
    print("TRIVIAL and green (parity claimed on <=2 cases):", len(thin))
    print("  " + " ".join(thin[:14]) + (" ..." if len(thin) > 14 else ""))

    # Coverage must be measured from the FUNCTION a gate names, not from the area's directory name: most areas are
    # opaque (w8_approvalans_fc15b6), so substring-matching area names against c_fn undercounts coverage to noise.
    funcs = collections.Counter()
    for area, path in fixtures.items():
        try:
            with open(path, encoding="utf-8", errors="replace") as fh:
                for i, line in enumerate(fh):
                    if i >= 3:
                        break
                    try:
                        fn = json.loads(line).get("func")
                    except ValueError:
                        continue
                    if fn:
                        funcs[fn] += 1
        except OSError:
            pass
    if os.path.isfile(POP):
        pop = json.load(open(POP, encoding="utf-8"))
        c_fns = {meta.get("c_fn") for meta in pop.values() if meta.get("c_fn")}
        # C symbols carry an area prefix (wf2_sanitize_chat_image_filename) while the gate names the Python
        # function (sanitize_chat_image_filename), so exact equality undercounts: match on the '_' suffix too.
        tails = collections.Counter()
        for c_fn in c_fns:
            tails[c_fn.split("_")[-1]] += 1
        matched = {fn for fn in funcs if fn in c_fns or any(c.endswith("_" + fn) for c in c_fns)}
        print(f"pop_index functions: {len(c_fns)}  gate funcs seen: {len(funcs)}  of those present in the index: {len(matched)}")
        print(f"port surface gated: {100.0 * len(matched) / max(1, len(c_fns)):.1f}% of {len(c_fns)} indexed C functions")


if __name__ == "__main__":
    main()
