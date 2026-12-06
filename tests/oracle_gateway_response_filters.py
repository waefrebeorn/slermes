#!/usr/bin/env python3
"""Oracle for gateway/response_filters.py:is_partial_silence_marker.

The harness streams candidate buffers and prints the C verdict; this recomputes
it from the LIVE marker set, so a marker added upstream (or a drifted label)
shows up as a mismatch instead of as a silently narrower port.
"""
import json
import os
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    from gateway import response_filters as rf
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
        fn = c.get("fn")
        i = c.get("in") or {}
        try:
            if fn == "partial":
                want = rf.is_partial_silence_marker(i["text"])
            else:
                continue
        except Exception as exc:                       # noqa: BLE001
            print(f"MISMATCH {c.get('case')} ({fn}): python raised {exc!r}")
            mism += 1
            continue
        got = c["out"]
        want_json = bool(want)
        if bool(got) != want_json:
            mism += 1
            print(f"MISMATCH {c.get('case')} ({fn}): C={str(got)[:240]} "
                  f"PY={want_json!r}"[:400])
    if total == 0:
        print("ORACLE gateway_response_filters: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE gateway_response_filters: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
