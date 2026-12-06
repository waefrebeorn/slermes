#!/usr/bin/env python3
"""Oracle for the pure helpers of hermes_cli/approvals_suggest.py.

Two ops, both recomputed from the LIVE module for every case:
    is_unsafe_class(description) -> bool
    derive_glob(normalized)      -> str | None

The C ports live in src/tools/approval.c (approval_is_unsafe_class,
approval_derive_glob). Nothing here trusts the fixture's `out`; it is the
question the harness answered, and this file recomputes the answer.
"""
import json
import os
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    from hermes_cli import approvals_suggest as asg   # noqa: E402
    # derive_glob calls into tools.approval_floors at call time; import it now so a
    # missing dep surfaces here instead of as a false mismatch per case.
    import tools.approval_floors                        # noqa: F401,E402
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
        op = c.get("op") or c.get("func") or c.get("fn")
        i = c.get("in") or {}
        try:
            if op == "is_unsafe_class":
                want = asg.is_unsafe_class(i.get("value") or "")
            elif op == "derive_glob":
                want = asg.derive_glob(i.get("value") or "")
            else:
                continue
        except Exception as exc:                       # noqa: BLE001
            print(f"MISMATCH {c.get('case')} ({op}): python raised {exc!r}")
            mism += 1
            continue
        raw = c["out"]
        if isinstance(raw, dict) and set(raw) == {"str"}:
            raw = raw["str"]
        if raw != want:
            mism += 1
            print(f"MISMATCH {c.get('case')} ({op}): C={str(c['out'])[:240]} "
                  f"PY={want!r}"[:400])
    if total == 0:
        print("ORACLE approvals_suggest: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE approvals_suggest: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
