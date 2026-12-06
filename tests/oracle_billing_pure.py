#!/usr/bin/env python3
"""Oracle for the pure slice of agent/billing_view.py.

tests/t_port_billing_pure.c ports ``_parse_payment_method`` and emitted nothing else, so the C
answer was never checked against anything. This recomputes ``want`` from the LIVE module for every
case the harness answers and diffs it against the fixture.

    {"op":"ts_parse_payment_method","in":{"value":<raw>},"out":<PaymentMethodInfo|null>}

C has no dataclass, so its answer is the parsed fields as a JSON object; ``None`` (not a payment
method at all) is JSON null, which is the whole point of the None half being distinguishable from
an "unknown" kind.
"""
import dataclasses
import json
import os
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    from agent import billing_view as bv               # noqa: E402
except ImportError:
    _venv = os.path.expanduser("~/hermes-agent/.venv/Scripts/python.exe")
    if not os.path.isfile(_venv):
        _venv = os.path.expanduser("~/hermes-agent/.venv/bin/python")
    if os.path.isfile(_venv) and \
            os.path.abspath(sys.executable) != os.path.abspath(_venv):
        os.execv(_venv, [_venv, os.path.abspath(__file__)] + sys.argv[1:])
    raise


def main() -> int:
    total = mism = 0
    for line in sys.stdin.read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            c = json.loads(line)
        except ValueError:
            continue
        total += 1
        op = c.get("op")
        i = c.get("in") or {}
        try:
            if op == "ts_parse_payment_method":
                got = bv._parse_payment_method(i.get("value"))
                want = None if got is None else dataclasses.asdict(got)
            elif op == "unknown":
                # The harness flags an op it does not implement; it is not an answer.
                print(f"MISMATCH {c.get('case')} ({op}): harness does not implement this op")
                mism += 1
                continue
            else:
                continue
        except Exception as exc:                       # noqa: BLE001
            print(f"MISMATCH {c.get('case')} ({op}): python raised {exc!r}")
            mism += 1
            continue
        if c.get("out") != want:
            mism += 1
            print(f"MISMATCH {c.get('case')} ({op}): C={str(c.get('out'))[:240]} "
                  f"PY={want!r}"[:400])
    if total == 0:
        print("ORACLE billing_pure: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE billing_pure: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
