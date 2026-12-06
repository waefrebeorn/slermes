#!/usr/bin/env python3
"""Oracle for the Actual base-URL helpers ported from hermes_cli/auth.py.

The harness (tests/t_port_auth_url.c) is argv-mode: it reads a JSON array of
{"op","arg"} and answers is_local / normalize. Both predicates live in the live
reference, so this recomputes each answer there and never trusts the fixture.
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

from hermes_cli.auth import (  # noqa: E402
    is_actual_local_base_url,
    normalize_actual_base_url,
)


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
        op = c.get("op")
        if op not in ("is_local", "normalize"):
            continue
        total += 1
        arg = c.get("arg")
        s = "" if arg is None else arg
        try:
            if op == "is_local":
                want = is_actual_local_base_url(s)
            else:
                want = normalize_actual_base_url(s)
        except Exception as exc:  # noqa: BLE001
            print(f"MISMATCH {op} {s!r}: python raised {exc!r}")
            mism += 1
            continue
        if c.get("out") != want:
            mism += 1
            print(f"MISMATCH {op} {s!r}: C={c.get('out')!r} PY={want!r}")
    if total == 0:
        print("ORACLE auth_url: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE auth_url: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
