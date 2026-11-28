#!/usr/bin/env python3
"""audit_pop_annotations.py -- find PoP annotations that cannot be telling the truth.

The PoP marker is the project's "ported" signal:

    /* PoP: <c_function> @ <py_module>:<py_function> */

A single C function maps to exactly ONE Python function. When the same C name carries annotations for
several DIFFERENT Python functions, at most one of them can be a real port and the rest are false
evidence -- and any scanner that counts PoP lines as PORTED inflates the board by that much.

Measured examples this tool was written to catch:

    /* PoP: cmd_model @ hermes_cli/codex_models.py:get_codex_model_ids */
    /* PoP: cmd_model @ hermes_cli/codex_runtime_switch.py:apply */
    /* PoP: cmd_model @ hermes_cli/codex_runtime_switch.py:get_current_runtime */
            ... 28 distinct Python functions for ONE C function

    /* PoP: str_in_list @ agent/monitoring/gateway_health.py:_allowed_logger */
    /* PoP: str_in_list @ agent/monitoring/gateway_health.py:_safe_metric_value */
    /* PoP: str_in_list @ agent/monitoring/gateway_health.py:_base_attrs */
            a str-membership helper cannot implement _base_attrs

Scope is deliberately narrow: this reports AMBIGUITY (one C name, many Python functions). It cannot tell
you which of the claims is the true one -- that needs reading the body -- so the output is a work list,
not a verdict.

Usage:
  python scripts/audit_pop_annotations.py                 # summary + worst offenders
  python scripts/audit_pop_annotations.py --full          # every ambiguous name
  python scripts/audit_pop_annotations.py --json          # machine-readable
Exit code is 1 when any ambiguity exists, so it can gate CI.
"""
from __future__ import annotations

import argparse
import collections
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(REPO, "src")

POP = re.compile(r"/\*\s*PoP:\s*([A-Za-z_]\w*)\s*@\s*([\w./\-]+)\s*:\s*([\w.]+)\s*\*/")


def scan() -> tuple[dict[str, set[tuple[str, str]]], list[tuple[str, int, str, str, str]]]:
    """-> ({c_name: {(py_module, py_fn)}}, [(file, line, c_name, py_module, py_fn)])"""
    claims: dict[str, set[tuple[str, str]]] = collections.defaultdict(set)
    sites: list[tuple[str, int, str, str, str]] = []
    for root, _dirs, files in os.walk(SRC):
        for fname in files:
            if not fname.endswith((".c", ".h")):
                continue
            path = os.path.join(root, fname)
            try:
                text = open(path, encoding="utf-8", errors="replace").read()
            except OSError:
                continue
            rel = os.path.relpath(path, REPO)
            for lineno, line in enumerate(text.splitlines(), 1):
                for m in POP.finditer(line):
                    cname, mod, fn = m.group(1), m.group(2), m.group(3)
                    claims[cname].add((mod, fn))
                    sites.append((rel, lineno, cname, mod, fn))
    return claims, sites


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--full", action="store_true", help="list every ambiguous C name")
    ap.add_argument("--json", action="store_true", help="machine-readable output")
    args = ap.parse_args()

    claims, sites = scan()
    ambiguous = {k: v for k, v in claims.items() if len(v) > 1}
    total_claims = sum(len(v) for v in ambiguous.values())
    false_claims = total_claims - len(ambiguous)   # at most one claim per name can be true

    per_file = collections.Counter()
    for rel, _ln, cname, _mod, _fn in sites:
        if cname in ambiguous:
            per_file[rel] += 1

    if args.json:
        print(json.dumps({
            "annotated_names": len(claims),
            "ambiguous_names": len(ambiguous),
            "claims_on_ambiguous_names": total_claims,
            "false_claims_upper_bound": false_claims,
            "worst": {k: sorted(v) for k, v in
                      sorted(ambiguous.items(), key=lambda kv: -len(kv[1]))[:40]},
            "files": {k: v for k, v in per_file.most_common(40)},
        }, indent=2))
        return 1 if ambiguous else 0

    print(f"PoP-annotated C names: {len(claims)}")
    print(f"names claiming MORE THAN ONE python function: {len(ambiguous)}")
    print(f"annotations riding on those names: {total_claims}")
    print(f"claims that cannot all be true (upper bound): {false_claims}")
    print()
    print("A single C function ports a single Python function. Where one name carries several, at most")
    print("one is real; the rest are false PORTED evidence for whatever scanner reads these markers.")
    print()
    shown = ambiguous.items() if args.full else sorted(ambiguous.items(), key=lambda kv: -len(kv[1]))[:15]
    for cname, targets in shown:
        print(f"  {cname}  -> {len(targets)} distinct python functions")
        for mod, fn in sorted(targets)[:6]:
            print(f"      {mod}:{fn}")
        if len(targets) > 6:
            print(f"      ... {len(targets) - 6} more")
    if not args.full and len(ambiguous) > 15:
        print(f"\n  ... {len(ambiguous) - 15} more (use --full)")
    print("\nworst files by ambiguous annotations:")
    for rel, n in per_file.most_common(10):
        print(f"  {n:5d}  {rel}")
    return 1 if ambiguous else 0


if __name__ == "__main__":
    raise SystemExit(main())
