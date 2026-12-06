#!/usr/bin/env python3
"""Oracle for the pure slice of agent/battery.py (ported in src/agent/battery.c).

The harness (tests/t_port_battery.c) emits one JSON line per case:
    {"op":"status","case":<id>,"in":{available,percent,plugged},"out":{...projection...}}
This recomputes `want` from the LIVE module and grades the port against it. Only the pure
surface is measured: battery_category / battery_glyph / format_battery. The reading source
(read_battery / _read_battery_uncached) reads the host via psutil and is not ported.
"""
import json
import os
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    import agent.battery as bat                     # noqa: E402
except ImportError:
    _venv = os.path.expanduser("~/hermes-agent/.venv/Scripts/python.exe")
    if not os.path.isfile(_venv):
        _venv = os.path.expanduser("~/hermes-agent/.venv/bin/python")
    if os.path.isfile(_venv) and \
            os.path.abspath(sys.executable) != os.path.abspath(_venv):
        os.execv(_venv, [_venv, os.path.abspath(__file__)] + sys.argv[1:])
    raise


def project(inp):
    """The dataclass fields plus the three pure helpers, in the harness's key order."""
    status = bat.BatteryStatus(
        available=bool(inp.get("available", False)),
        percent=inp.get("percent"),
        plugged=inp.get("plugged"),
    )
    return {
        "available": status.available,
        "percent": status.percent,
        "plugged": status.plugged,
        "category": bat.battery_category(status),
        "glyph": bat.battery_glyph(status),
        "format": bat.format_battery(status),
    }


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
        op = c.get("op") or c.get("func")
        i = c.get("in") or {}
        try:
            if op == "status":
                want = project(i)
            else:
                continue
        except Exception as exc:                       # noqa: BLE001
            print(f"MISMATCH {c.get('case')} ({op}): python raised {exc!r}")
            mism += 1
            continue
        raw = c["out"]
        if raw != want:
            mism += 1
            print(f"MISMATCH {c.get('case')} ({op}): C={str(c['out'])[:240]} "
                  f"PY={want!r}"[:400])
    if total == 0:
        print("ORACLE battery: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE battery: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
