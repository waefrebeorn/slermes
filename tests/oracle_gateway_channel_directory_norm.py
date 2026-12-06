"""Oracle for the `gateway_channel_directory_norm` area:
gateway/channel_directory.py:_normalize_adapter_channels vs the C port.

One fixture case per line: {"value": <any JSON>}. The harness feeds that value through the port and prints the
normalised list; this runs the same value through the live reference and compares the whole list, including
ordering, because the reference's dedupe is first-wins.

The cases cover the rules that are easy to get subtly wrong: non-list input returns [], non-dict entries are
skipped, id and name are stripped, an entry with an empty name after stripping is DROPPED (not defaulted),
name falls back to the id only when the key is missing or falsy, type defaults to "dm" for both missing and
falsy values, thread_id/guild are kept only when truthy and are stringified (5 -> "5"), numbers are coerced to
strings for id and name, and unknown keys never reach the output.
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

from gateway.channel_directory import _normalize_adapter_channels  # noqa: E402
import os


def main() -> int:
    rows = []
    for line in sys.stdin.read().split(chr(10)):
        line = line.strip()
        if not line:
            continue
        try:
            obj = json.loads(line)
            rows.append(obj.get("out") if isinstance(obj, dict) and "out" in obj else obj)
        except json.JSONDecodeError as exc:
            print(f"MISMATCH gateway_channel_directory_norm: unparseable harness row {line[:120]!r} ({exc})",
                  file=sys.stderr)
            return 1

    fx = "tests/fixtures/gateway_channel_directory_norm.jsonl"
    for arg in sys.argv[1:]:
        if arg.endswith(".jsonl"):
            fx = arg
    try:
        with open(fx, encoding="utf-8") as fh:
            cases = [json.loads(ln) for ln in fh.read().split(chr(10)) if ln.strip()]
    except OSError as exc:
        print(f"MISMATCH gateway_channel_directory_norm: cannot read the fixture ({exc})", file=sys.stderr)
        return 1

    mism = 0
    if len(rows) != len(cases):
        mism += 1
        print(f"MISMATCH gateway_channel_directory_norm: harness answered {len(rows)} rows for {len(cases)} cases",
              file=sys.stderr)

    for i, (got, case) in enumerate(zip(rows, cases)):
        want = _normalize_adapter_channels(case.get("value"))
        if got != want:
            mism += 1
            print(f"MISMATCH case {i} value={case.get('value')!r}", file=sys.stderr)
            print(f"  got : {got!r}", file=sys.stderr)
            print(f"  want: {want!r}", file=sys.stderr)

    print(f"ORACLE gateway_channel_directory_norm: {len(cases)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
