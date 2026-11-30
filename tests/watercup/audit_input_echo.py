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


def _records(payload: bytes) -> list[str]:
    """Split on the record terminator ONLY. str.splitlines() also splits on U+2028, U+2029, \x0b, \x0c, \x1c-\x1e and
    \x85 -- all of which are legal unescaped characters INSIDE a JSON string. w25_asyncdeleg_9f3438 has a case named
    "line-separator-2028" that deliberately carries one, and splitlines() cut it in half, so the audit reported 17
    records "missing" across six areas when the harness had emitted every one. A measuring device that cannot read its
    own input is not measuring."""
    text = payload.decode("utf-8", "replace")
    return [ln[:-1] if ln.endswith("\r") else ln for ln in text.split("\n")]
# Fields a harness is EXPECTED to change before echoing: they are state the call mutates and reports, not the question.
# plugin_revive legitimately rewrites `state` (that is what the ported function does), and comparing it reported 160+
# rows of "MUTATED" that were the answer, not the question.
MUTABLE_KEYS = ("state", "scaffolds", "args_after", "post")
# Names whose value is a clock reading. The harness echo and the fixture were recorded at different moments, so a
# mismatch here says nothing about whether the question was rewritten.
VOLATILE_NAME = __import__("re").compile(r"(expires|_at$|^at$|timestamp|_time$|_ms$|duration|elapsed|now)", __import__("re").I)

# Three outcomes, not one. A key can differ because (a) the harness echoes its ANSWER under a name the fixture uses for
# its input -- codex_event_content emits the extracted `delta` back under `event`, so comparing them compares an answer
# to a question; (b) the value is a clock; or (c) the harness genuinely substituted a different input, which is the only
# one that means "the oracle was asked something else".
KIND_ORDER = {"MUTATED": 0, "VOLATILE": 1, "NAME_COLLISION": 2}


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
        for line in _records(raw):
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
        for line in _records(run.stdout):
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
            ans = json.dumps({k2: got.get(k2) for k2 in ("out", "ret", "result")}, sort_keys=True, default=str)
            for k, v in ask.items():
                if k not in echo or k in MUTABLE_KEYS:
                    continue
                if echo[k] == v:
                    continue
                if json.dumps(v, default=str) in ans:
                    kind = "NAME_COLLISION"
                elif VOLATILE_NAME.search(k):
                    kind = "VOLATILE"
                else:
                    kind = "MUTATED"
                findings.append((area, kind, f"row {i} {k}: asked {json.dumps(v)[:40]} got {json.dumps(echo[k])[:40]}"))
                break
    findings.sort(key=lambda r: (KIND_ORDER.get(r[1], 9), r[0]))
    for area, kind, detail in findings:
        print(f"{kind:10s} {area:44s} {detail}")
    from collections import Counter
    c = Counter(k for _a, k, _d in findings)
    print(f"\n{len(findings)} finding(s) across {len(areas)} area(s) checked")
    print(f"  MUTATED={c.get('MUTATED',0)} VOLATILE={c.get('VOLATILE',0)} "
          f"NAME_COLLISION={c.get('NAME_COLLISION',0)} ROW_COUNT={c.get('ROW COUNT',0)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
