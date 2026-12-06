#!/usr/bin/env python3
"""Oracle for agent/turn_retry_state.py -- TurnRetryState.

Reads {"func":"fields","in":{"set":<name>|null}} lines on stdin and prints, for each,
every dataclass field with its value after setting that one field to True.
Mirrors tests/t_port_turn_retry_state.c case for case.
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

from agent.turn_retry_state import TurnRetryState  # noqa: E402
import os

# BOOL SLICE ONLY. The dataclass has 26 fields; three are ints the C model does not
# carry at all (invalid_encrypted_content_retry_visit, reasoning_mandatory_retry_visit,
# auto_recovery_cycles_used). They are recorded as F2 in docs/dev/parity-findings.md and
# are deliberately NOT compared here, so this gate states exactly what it verifies.
FIELDS = [f for f, spec in TurnRetryState.__dataclass_fields__.items() if spec.type == "bool"]


def main() -> None:
    n = 0
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        rec = json.loads(line)
        if rec.get("func") == "ints":
            spec = rec.get("in") or {}
            vf = spec.get("visit_field")
            vv = spec.get("visit_value")
            cy = spec.get("cycles")
            st = TurnRetryState()
            if vf:
                setattr(st, vf, vv)
            if cy is not None:
                st.auto_recovery_cycles_used = cy
            n += 1
            out = {
                # -1 is the C sentinel for Python's None, and the comparison uses it
                # in both the input echo and the answer so the two sides stay aligned.
                "invalid_encrypted_content_retry_visit":
                    -1 if st.invalid_encrypted_content_retry_visit is None else st.invalid_encrypted_content_retry_visit,
                "reasoning_mandatory_retry_visit":
                    -1 if st.reasoning_mandatory_retry_visit is None else st.reasoning_mandatory_retry_visit,
                "auto_recovery_cycles_used": st.auto_recovery_cycles_used,
            }
            print(json.dumps({"case": n, "fn": "ints", "in": {
                "visit_field": vf, "visit_value": -1 if vv is None else vv,
                "cycles": -1 if cy is None else cy}, "out": out}))
            continue
        name = (rec.get("in") or {}).get("set")
        st = TurnRetryState()
        if name is not None:
            setattr(st, name, True)
        n += 1
        out = {f: bool(getattr(st, f)) for f in FIELDS}
        print(json.dumps({"case": n, "fn": "fields", "in": {"set": name}, "out": out}))


if __name__ == "__main__":
    main()
