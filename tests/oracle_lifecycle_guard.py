#!/usr/bin/env python3
"""Oracle for cron/lifecycle_guard.contains_gateway_lifecycle_command.

tests/t_port_lifecycle_guard.c is self-driving: it feeds 14 texts (a gateway
lifecycle shell command, benign prose about an API gateway, an explicit
``hermes gateway start`` that must stay allowed, empty text) and prints
``{"text": ..., "out": 0|1}``. The oracle recomputes each verdict with the live
guard, so the C pattern's fidelity is what is being measured.

The live guard calls ``tools.shell_heredoc.strip_inert_heredoc_bodies`` first
and reads the ACTIVE PROFILE inside the profile-flag branch. The oracle pins
that branch off its host: the area's cases carry no ``-p/--profile`` selector,
and a host profile name would make the verdict machine-dependent rather than a
property of the pattern.
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

from cron import lifecycle_guard as lg                  # noqa: E402
import os


def main() -> int:
    total = mism = 0
    # No profile identity: _named_profile_is_current then cannot prove
    # self-targeting and returns False, exactly like a host without a profile.
    lg._named_profile_is_current = lambda named: False
    for line in sys.stdin.read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            c = json.loads(line)
        except ValueError:
            continue
        if "text" in c:
            text = c.get("text")
        elif isinstance(c.get("in"), dict):
            text = c["in"].get("text")
        else:
            continue
        if text is None:
            text = ""
        total += 1
        try:
            want = 1 if lg.contains_gateway_lifecycle_command(text) else 0
        except Exception as exc:                        # noqa: BLE001
            print(f"MISMATCH {text!r}: python raised {exc!r}")
            mism += 1
            continue
        if c.get("out") != want:
            mism += 1
            print(f"MISMATCH {text!r}: C={c.get('out')!r} PY={want!r}"[:400])
    if total == 0:
        print("ORACLE lifecycle_guard: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE lifecycle_guard: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
