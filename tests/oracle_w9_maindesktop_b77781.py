#!/usr/bin/env python3
"""Differential oracle for upstream Hermes hermes_cli/main_desktop.py
(w9_maindesktop_b77781 gate): the live _macos_signing_downgrade_error decides."""
import importlib.util
import json
import sys
import types
import os

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
sys.stderr.reconfigure(encoding="utf-8", errors="replace")
Q = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
if Q not in sys.path:
    sys.path.insert(0, Q)


def _mod(name, **attrs):
    m = types.ModuleType(name)
    for k, v in attrs.items():
        setattr(m, k, v)
    sys.modules[name] = m
    return m


hcli = _mod("hermes_cli")
hcli.__path__ = []
_mod("hermes_cli.desktop_console",
     desktop_console_output=lambda *a, **k: None,
     desktop_launch_notice=lambda *a, **k: None)
hplat = _mod("hermes_platform")
hplat.__path__ = []
_mod("hermes_platform.host", facts=types.SimpleNamespace())

SRC = Q + "/hermes_cli/main_desktop.py"
spec = importlib.util.spec_from_file_location("maindesktop_w9_live", SRC)
live = importlib.util.module_from_spec(spec)
sys.modules["maindesktop_w9_live"] = live
spec.loader.exec_module(live)

cases = mism = 0
for line in sys.stdin:
    line = line.strip()
    if not line:
        continue
    try:
        r = json.loads(line)
    except Exception:
        continue
    func = r.get("func")
    try:
        if func == "sign":
            installed = r.get("installed")
            rebuilt = r.get("rebuilt")
            if not isinstance(installed, dict):
                installed = None
            if not isinstance(rebuilt, dict):
                rebuilt = None
            py = live._macos_signing_downgrade_error(installed, rebuilt)
        else:
            continue
    except Exception as exc:
        print(f"LIVE ERROR {func} args={r}: {exc!r}", file=sys.stderr)
        continue
    cases += 1
    got = r.get("out")
    if py != got:
        mism += 1
        print(f"MISMATCH {func} args={r} py={py!r} c={got!r}", file=sys.stderr)

print(f"ORACLE w9_maindesktop_b77781: {cases} cases, {mism} mismatches")
sys.exit(1 if mism else 0)
