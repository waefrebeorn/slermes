#!/usr/bin/env python3
"""Oracle for the `gateway_command_errors` area: hermes_cli/gateway_command_errors.py vs the C port.

The harness prints one line per case with the verb it extracted or the guidance lines it produced. This
builds the SAME exceptions the reference expects -- a real SystemctlUnavailableError and real
subprocess.CalledProcessError objects, including negative return codes so str(exc) goes through CPython's
signal table -- calls explain_service_failure on them, and compares line for line.

That matters for the signal cases: the port carries its own signal-name table, and the only honest ruler is
what this interpreter prints for the same exception.
"""
import json
import subprocess
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

import hermes_cli.gateway_command_errors as G  # noqa: E402
import os


def explain(kind, cmd, rc):
    if kind == "unavailable":
        exc = G.SystemctlUnavailableError()
    elif kind == "cpe":
        exc = subprocess.CalledProcessError(returncode=rc, cmd=cmd)
    else:
        exc = ValueError("not a service failure")
    return G.explain_service_failure(exc)


CASES = {
    "verb_list_start": ("verb", ["systemctl", "--user", "start", "hermes-gateway"]),
    "verb_list_stop": ("verb", ["systemctl", "--user", "stop", "hermes-gateway"]),
    "verb_list_restart": ("verb", ["systemctl", "--user", "restart", "hermes-gateway"]),
    "verb_list_none": ("verb", ["systemctl", "--user", "status", "hermes-gateway"]),
    "verb_str_restart": ("verb", "systemctl --user restart hermes-gateway"),
    "verb_str_whitespace": ("verb", "  systemctl\t--user\nstop  hermes-gateway"),
    "verb_str_substring": ("verb", "restarting-gateway"),
    "verb_str_empty": ("verb", ""),
    "verb_null": ("verb", None),
    "no_systemctl": ("explain", "unavailable", None, None),
    "unexplained": ("explain", "other", None, None),
    "failed_start": ("explain", "cpe", ["systemctl", "--user", "start", "hermes-gateway"], 1),
    "failed_stop": ("explain", "cpe", ["systemctl", "--user", "stop", "hermes-gateway"], 3),
    "failed_restart": ("explain", "cpe", ["systemctl", "--user", "restart", "hermes-gateway"], 1),
    "failed_noverb": ("explain", "cpe", ["systemctl", "--user", "status", "hermes-gateway"], 5),
    "failed_str_cmd": ("explain", "cpe", "systemctl --user stop hermes-gateway", 2),
    "failed_signal_term": ("explain", "cpe", ["systemctl", "--user", "start", "hermes-gateway"], -15),
    "failed_signal_kill": ("explain", "cpe", ["systemctl", "--user", "start", "hermes-gateway"], -9),
    "failed_rc_string": ("explain", "cpe", ["systemctl", "--user", "start", "hermes-gateway"], 7),
}


def main() -> int:
    rows = []
    for line in sys.stdin.read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH gateway_command_errors: unparseable line {line!r} ({exc})", file=sys.stderr)
            return 1

    mism = 0
    graded = 0
    for row in rows:
        case = row.get("case")
        spec = CASES.get(case)
        if spec is None:
            mism += 1
            print(f"MISMATCH {case}: the harness emitted a case this oracle has no expectation for",
                  file=sys.stderr)
            continue
        graded += 1

        if spec[0] == "verb":
            cmd = spec[1]
            # _verb_for takes the exception; build one so the reference's own isinstance path runs.
            exc = subprocess.CalledProcessError(returncode=1, cmd=cmd)
            want = G._verb_for(exc)
            got = row.get("verb")
            if got != want:
                mism += 1
                print(f"MISMATCH {case}: verb got={got!r} want={want!r} (cmd={cmd!r})", file=sys.stderr)
            continue

        _, kind, cmd, rc = spec
        want = explain(kind, cmd, rc)
        got = row.get("lines")
        if want is None or got is None:
            if (want is None) != (got is None):
                mism += 1
                print(f"MISMATCH {case}: lines got={got!r} want={want!r}", file=sys.stderr)
            continue
        if list(got) != list(want):
            mism += 1
            print(f"MISMATCH {case}: lines differ", file=sys.stderr)
            for i in range(max(len(got), len(want))):
                g = got[i] if i < len(got) else "<missing>"
                w = want[i] if i < len(want) else "<missing>"
                if g != w:
                    print(f"    line {i}: got={g!r}\n             want={w!r}", file=sys.stderr)

    if len(rows) != len(CASES):
        mism += 1
        print(f"MISMATCH gateway_command_errors: harness emitted {len(rows)} rows, oracle knows {len(CASES)}",
              file=sys.stderr)

    print(f"ORACLE gateway_command_errors: {graded} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
