#!/usr/bin/env python3
"""audit_input_echo.py -- does the harness change the case before it grades it?

t_port_cron_delivery_preds.c documents `{"fn":"seed","is_dm":0|1,...}` and then read is_dm with json_get_bool, which
answers 0 for a JSON *number* 1. So an is_dm:1 case became is_dm:0, the harness ECHOED is_dm:0, the oracle replayed the
echoed input, and three seed cases passed without ever touching the DM branch. The area reported "0 mismatches" and was
telling the truth about a question nobody had asked.

The oracle cannot catch this by construction: it grades what the harness prints. Only the fixture can say what was asked,
so this compares the two, field by field, for every area.

Read-only. Reports areas where the echoed input differs from the fixture's input; exit 0 always.
"""
from __future__ import annotations

import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TESTS = os.path.join(REPO, "tests")
FIXTURES = os.path.join(TESTS, "fixtures")
BIN = os.path.join(REPO, ".testbin", "bake_all")
ANSWER_KEYS = ("out", "ret", "result", "answer")
# Fields a harness is EXPECTED to change before echoing: they are state the call mutates and reports, not the question.
# plugin_revive legitimately rewrites `state` (that is what the ported function does), and comparing it reported 160+
# rows of "MUTATED" that were the answer, not the question.
MUTABLE_KEYS = ("state", "scaffolds", "args_after", "post")


def asked(rec: dict) -> dict:
    """What the case ASKED: everything except the answer."""
    return {k: v for k, v in rec.items() if k not in ANSWER_KEYS}


def main() -> int:
    only = sys.argv[1] if len(sys.argv) > 1 else None
    areas = sorted(f[:-4] for f in os.listdir(BIN) if f.endswith(".exe")) if os.path.isdir(BIN) else []
    if only:
        areas = [a for a in areas if a == only or only in a]
    findings = []
    for area in areas:
        exe = os.path.join(BIN, area + ".exe")
        fx = os.path.join(FIXTURES, area + ".jsonl")
        if not (os.path.isfile(exe) and os.path.isfile(fx)):
            continue
        raw = open(fx, "rb").read()
        asked_rows = []
        for line in raw.decode("utf-8", "replace").splitlines():
            line = line.strip()
            if not line:
                continue
            try:
                asked_rows.append(asked(json.loads(line)))
            except Exception:
                asked_rows.append(None)
        try:
            run = subprocess.run([exe], input=raw, capture_output=True, timeout=120)
        except Exception:
            continue
        out_rows = []
        for line in run.stdout.decode("utf-8", "replace").splitlines():
            line = line.strip()
            if not line.startswith("{"):
                continue
            try:
                out_rows.append(json.loads(line))
            except Exception:
                pass
        if len(out_rows) != len(asked_rows):
            findings.append((area, "ROW COUNT", f"asked {len(asked_rows)} got {len(out_rows)}"))
            continue
        for i, (ask, got) in enumerate(zip(asked_rows, out_rows)):
            if ask is None:
                continue
            # The echo is "in" when the harness nests it; otherwise the row itself carries the fields.
            echo = got.get("in") if isinstance(got.get("in"), dict) else {k: v for k, v in got.items() if k not in ANSWER_KEYS}
            # Only fields the harness actually echoes can be compared; the fixture often drives more fields than it echoes.
            for k, v in ask.items():
                if k not in echo or k in MUTABLE_KEYS:
                    continue
                if echo[k] != v:
                    findings.append((area, "MUTATED", f"row {i} {k}: asked {json.dumps(v)[:40]} got {json.dumps(echo[k])[:40]}"))
                    break
    for area, kind, detail in findings:
        print(f"{kind:10s} {area:44s} {detail}")
    print(f"\n{len(findings)} finding(s) across {len(areas)} area(s) checked")
    return 0


if __name__ == "__main__":
    sys.exit(main())
