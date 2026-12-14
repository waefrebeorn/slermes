#!/usr/bin/env python3
"""Oracle for the `inline_source` area: gateway/status_inline_source.py vs the C port.

  st_inline_source_flag_index  <- inline_source_flag_index
  st_command_line_runs_inline  <- command_line_runs_inline_source

Fixture: one case per line, {"cmd": "..."} split on whitespace (the fixtures use no quoting, so the harness's
posix=False split and this one agree and the comparison is about the option walk).

What the cases pin down, straight from the docstring's own examples: a plain `python -c` is inline source; the
operand-taking options (-X/-W/-Q and the long --check-hash-based-pycs/--jit) consume the NEXT token, so the `-c`
behind them still counts; an `--opt=value` does not; a clustered short option consumes the rest of the cluster as
its attached value, so `-Xc` is `-X c` and NOT inline source; `--` ends the option block; the first non-option
token ends it too, so `python -m hermes_cli.main` never matches; and everything after `-c` is data, so a trailing
`-m hermes_cli.main gateway run` does not change the answer.
"""
import json
import shlex
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

from gateway.status_inline_source import (  # noqa: E402
    command_line_runs_inline_source,
    inline_source_flag_index,
)


def split_like_harness(cmd: str) -> list[str]:
    """posix=False shlex: whitespace divides, quotes/backslashes are preserved as characters."""
    return shlex.split(cmd, posix=False) if cmd.strip() else []


def main() -> int:
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8", errors="replace")
        except Exception:  # noqa: BLE001
            pass

    rows = []
    for line in sys.stdin.read().split(chr(10)):
        line = line.strip()
        if not line:
            continue
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH inline_source: unparseable harness row {line[:120]!r} ({exc})", file=sys.stderr)
            return 1

    fx = "tests/fixtures/inline_source.jsonl"
    for arg in sys.argv[1:]:
        if arg.endswith(".jsonl"):
            fx = arg
    try:
        with open(fx, encoding="utf-8") as fh:
            cases = [json.loads(ln) for ln in fh.read().split(chr(10)) if ln.strip()]
    except OSError as exc:
        print(f"MISMATCH inline_source: cannot read the fixture ({exc})", file=sys.stderr)
        return 1

    mism = 0
    if len(rows) != len(cases):
        mism += 1
        print(f"MISMATCH inline_source: harness answered {len(rows)} rows for {len(cases)} cases", file=sys.stderr)

    for i, (got, case) in enumerate(zip(rows, cases)):
        cmd = case.get("cmd", "")
        toks = split_like_harness(cmd)
        want_flag = inline_source_flag_index(toks)
        want_runs = command_line_runs_inline_source(toks)
        if got.get("flag") != want_flag:
            mism += 1
            print(f"MISMATCH case {i} flag cmd={cmd!r} toks={toks}", file=sys.stderr)
            print(f"  got : {got.get('flag')!r}", file=sys.stderr)
            print(f"  want: {want_flag!r}", file=sys.stderr)
        if got.get("runs") != want_runs:
            mism += 1
            print(f"MISMATCH case {i} runs cmd={cmd!r}", file=sys.stderr)
            print(f"  got : {got.get('runs')!r}", file=sys.stderr)
            print(f"  want: {want_runs!r}", file=sys.stderr)

    print(f"ORACLE inline_source: {len(cases)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
