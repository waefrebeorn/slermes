#!/usr/bin/env python3
"""Oracle for the pure helpers of agent/account_usage.py.

tests/t_port_account_usage.c ports three string/number helpers and emitted no input echo, so no
oracle could recompute a case even if one had existed. This recomputes ``want`` from the LIVE
modules and diffs the fixture.

    {"fn":"title_case_slug","in":{"value":<str|null>},"out":<str|null>}
    {"fn":"fmt_usd","in":{"value":<number>},"out":"$1,234.56"}
    {"fn":"is_finite_num","in":{"value":<number>},"out":true}

Where the helpers live: ``_title_case_slug`` is in agent/account_usage.py itself; ``_fmt_usd`` and
``_is_finite_num`` moved to the Nous sibling (agent/account_usage_nous.py) and are not re-exported
by the account_usage facade, so those two are bound from the module that defines them.
"""
import json
import os
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    from agent import account_usage as au              # noqa: E402
    from agent import account_usage_nous as aun        # noqa: E402
except ImportError:
    _venv = os.path.expanduser("~/hermes-agent/.venv/Scripts/python.exe")
    if not os.path.isfile(_venv):
        _venv = os.path.expanduser("~/hermes-agent/.venv/bin/python")
    if os.path.isfile(_venv) and \
            os.path.abspath(sys.executable) != os.path.abspath(_venv):
        os.execv(_venv, [_venv, os.path.abspath(__file__)] + sys.argv[1:])
    raise

_title_case_slug = getattr(au, "_title_case_slug", None) or aun._title_case_slug
_fmt_usd = getattr(au, "_fmt_usd", None) or aun._fmt_usd
_is_finite_num = getattr(au, "_is_finite_num", None) or aun._is_finite_num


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
            if fn == "title_case_slug":
                want = _title_case_slug(i.get("value"))
            elif fn == "fmt_usd":
                want = _fmt_usd(i.get("value"))
            elif fn == "is_finite_num":
                want = _is_finite_num(i.get("value"))
            else:
                # Unknown/absent answer key: never silently skipped, or an empty harness would
                # read as a pass.
                print(f"MISMATCH {c.get('case')} ({fn}): harness does not implement this op")
                mism += 1
                continue
        except Exception as exc:                       # noqa: BLE001
            print(f"MISMATCH {c.get('case')} ({fn}): python raised {exc!r}")
            mism += 1
            continue
        if c.get("out") != want:
            mism += 1
            print(f"MISMATCH {c.get('case')} ({fn}): C={str(c.get('out'))[:240]} "
                  f"PY={want!r}"[:400])
    if total == 0:
        print("ORACLE account_usage: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE account_usage: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
