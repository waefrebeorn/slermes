#!/usr/bin/env python3
"""Oracle: agent_estop — the emergency-stop sentinel state machine.

Grades src/agent/estop.c against agent/estop.py by walking the SAME transitions the harness walks and
comparing engaged/rc step by step. The sentinel PATH is not compared (the two processes write into their own
homes); only that it names ESTOP, which is what the state machine actually promises.

The harness runs a fixed script rather than a case list, so this oracle does too: a fixture file exists only
so the area is discoverable by bake.
"""
from __future__ import annotations

import os
import sys
import tempfile

Q = os.environ.get("SLERMES_QUARRY") or os.path.expanduser("~/hermes-agent")
sys.path.insert(0, Q)

HOME = tempfile.mkdtemp(prefix="estop_oracle_")
os.environ["HERMES_HOME"] = HOME


def main() -> int:
    from agent import estop

    def send_present() -> bool:
        try:
            return os.path.exists(str(estop.sentinel_path()))
        except Exception:  # noqa: BLE001
            return False

    # Same script as tests/t_port_agent_estop.c, in the same order.
    sp = str(estop.sentinel_path())
    try:
        os.unlink(sp)
    except OSError:
        pass

    steps = []
    steps.append(("initial_not_engaged", bool(estop.is_engaged()), int(bool(estop.is_engaged())),
                  str(estop.sentinel_path())))
    engaged_path = estop.engage("test reason")
    steps.append(("after_engage", bool(estop.is_engaged()), 1, str(engaged_path)))
    dis = estop.disengage()
    steps.append(("after_disengage", bool(estop.is_engaged()), int(bool(dis)), str(estop.sentinel_path())))
    dis2 = estop.disengage()
    steps.append(("disengage_not_engaged", bool(estop.is_engaged()), int(bool(dis2)),
                  str(estop.sentinel_path())))
    p3 = estop.engage(None)
    steps.append(("engage_no_reason", bool(estop.is_engaged()), 1, str(p3)))
    p4 = estop.engage("second reason")
    steps.append(("engage_again_updates", bool(estop.is_engaged()), 1, str(p4)))
    estop.disengage()
    if send_present():
        print("WARNING oracle cleanup left a sentinel behind", file=sys.stderr)

    import json
    got = []
    for line in sys.stdin.buffer.read().decode("utf-8", "replace").splitlines():
        line = line.strip()
        if line.startswith("{"):
            got.append(json.loads(line))

    cases = mism = 0
    for idx, (step, engaged, rc, path) in enumerate(steps):
        cases += 1
        if idx >= len(got):
            mism += 1
            print(f"MISMATCH {step}: harness emitted no line", file=sys.stderr)
            continue
        rec = got[idx]
        if rec.get("step") != step:
            mism += 1
            print(f"MISMATCH at {idx}: harness step {rec.get('step')!r} != {step!r}", file=sys.stderr)
            continue
        if bool(rec.get("engaged")) != engaged or int(rec.get("rc")) != rc:
            mism += 1
            print(f"MISMATCH {step}: got engaged={rec.get('engaged')} rc={rec.get('rc')} "
                  f"want engaged={engaged} rc={rc}", file=sys.stderr)
            continue
        sentinel = rec.get("sentinel") or ""
        if not sentinel.rstrip("/").endswith("ESTOP"):
            mism += 1
            print(f"MISMATCH {step}: sentinel path {sentinel!r} does not name ESTOP", file=sys.stderr)

    if len(got) > len(steps):
        mism += 1
        print(f"MISMATCH: harness emitted {len(got)} lines, script has {len(steps)} steps", file=sys.stderr)

    print(f"ORACLE agent_estop: {cases} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
