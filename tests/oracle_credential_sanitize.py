#!/usr/bin/env python3
"""Oracle: credential_sanitize — the disk-safety boundary.

Grades src/agent/credential_persistence.c:sanitize_borrowed_credential_payload against
agent/credential_persistence.py:sanitize_borrowed_credential_payload.

The reference module imports nothing but hashlib/re/typing, so it is loaded straight from its own file
rather than through the `agent` package (whose __init__ pulls the runtime in).

Stdin: the harness's JSON per case -- {"provider": ..., "in": <payload json>, "out": <serialised result>}.
"""
from __future__ import annotations

import importlib.util
import json
import os
import sys

Q = os.environ.get("SLERMES_QUARRY") or os.path.expanduser("~/hermes-agent")
SRC = os.path.join(Q, "agent", "credential_persistence.py")


def load_reference():
    spec = importlib.util.spec_from_file_location("ref_credential_persistence", SRC)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main() -> int:
    ref = load_reference()
    fn = ref.sanitize_borrowed_credential_payload
    cases = mism = 0
    for line in sys.stdin.buffer.read().decode("utf-8", "replace").splitlines():
        line = line.strip()
        if not line or not line.startswith("{"):
            continue
        rec = json.loads(line)
        payload = json.loads(rec["in"])
        provider = rec.get("provider") or None
        want_raw = rec.get("out")
        want = json.loads(want_raw) if isinstance(want_raw, str) and want_raw else want_raw
        got = fn(payload, provider)
        cases += 1
        if got != want:
            mism += 1
            print(f"MISMATCH provider={provider!r} in={payload}", file=sys.stderr)
            print(f"  want={want}", file=sys.stderr)
            print(f"  got ={got}", file=sys.stderr)
    print(f"ORACLE credential_sanitize: {cases} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
