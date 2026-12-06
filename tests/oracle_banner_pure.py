#!/usr/bin/env python3
"""Oracle for the pure slice of hermes_cli/banner.py.

tests/t_port_banner_pure.c ports ``_format_context_length`` and ``_display_toolset_name``; the
fixture records what C answered, and this recomputes ``want`` from the LIVE module and diffs it.

    {"op":"ctx_len","arg":<int>,"out":"128K"}
    {"op":"toolset","arg":<str|null>,"out":"web"}
"""
import json
import os
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    from hermes_cli import banner as bn                 # noqa: E402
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
        try:
            if op == "ctx_len":
                # Python compares tokens against int divisors; a long long in C must stay an int
                # here or ">= 1000000" would be a different question.
                want = bn._format_context_length(int(c["arg"]))
            elif op == "toolset":
                want = bn._display_toolset_name(c.get("arg"))
            elif op == "unknown":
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
        print("ORACLE banner_pure: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE banner_pure: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
