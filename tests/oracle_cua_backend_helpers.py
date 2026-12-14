#!/usr/bin/env python3
"""Oracle for the `cua_backend_helpers` area:
tools/computer_use/cua_backend_driver.py:_wsl_windows_path_to_posix vs the C port.

The reference reads WSL-ness from the host through `from hermes_constants import is_wsl` INSIDE the function,
so the oracle installs a stub module named hermes_constants whose is_wsl() returns the case's flag. That is the
only seam: the path translation itself is the reference's own code, including PureWindowsPath's parts, which
which is what decides that a UNC path (two leading backslashes, server, share) has no drive and must come back
unchanged.

Cases worth having: a relative Windows-looking path (no leading drive -> unchanged), bare `C:` (no separator
after the colon, so the regex does not match -> unchanged), `C:\` on its own (drive + root -> /mnt/c), a
lowercase drive (lowercased in the mount path), a UNC path, and a path with `..` (kept verbatim: PureWindowsPath
does not normalise).
"""
import json
import sys
import types

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

import tools.computer_use.cua_backend_driver as CBD  # noqa: E402
import os


def with_wsl(flag: bool):
    """The reference imports hermes_constants inside the call, so the stub must be in sys.modules."""
    mod = types.ModuleType("hermes_constants")
    mod.is_wsl = lambda: flag
    sys.modules["hermes_constants"] = mod


def main() -> int:
    rows = []
    for line in sys.stdin.read().split(chr(10)):
        line = line.strip()
        if not line:
            continue
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH cua_backend_helpers: unparseable harness row {line[:120]!r} ({exc})",
                  file=sys.stderr)
            return 1

    fx = "tests/fixtures/cua_backend_helpers.jsonl"
    for arg in sys.argv[1:]:
        if arg.endswith(".jsonl"):
            fx = arg
    try:
        with open(fx, encoding="utf-8") as fh:
            cases = [json.loads(ln) for ln in fh.read().split(chr(10)) if ln.strip()]
    except OSError as exc:
        print(f"MISMATCH cua_backend_helpers: cannot read the fixture ({exc})", file=sys.stderr)
        return 1

    mism = 0
    if len(rows) != len(cases):
        mism += 1
        print(f"MISMATCH cua_backend_helpers: harness answered {len(rows)} rows for {len(cases)} cases",
              file=sys.stderr)

    for i, (got_row, case) in enumerate(zip(rows, cases)):
        with_wsl(bool(case.get("is_wsl")))
        want = CBD._wsl_windows_path_to_posix(case.get("value", ""))
        got = got_row.get("out")
        if got != want:
            mism += 1
            print(f"MISMATCH case {i} path={case.get('value')!r} is_wsl={case.get('is_wsl')}", file=sys.stderr)
            print(f"  got : {got!r}", file=sys.stderr)
            print(f"  want: {want!r}", file=sys.stderr)

    print(f"ORACLE cua_backend_helpers: {len(cases)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
