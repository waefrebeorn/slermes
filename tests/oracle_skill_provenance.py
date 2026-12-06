"""Oracle for the `skill_provenance` area: tools/skill_provenance.py vs lib/libskillusage/skill_provenance.c.

The harness reads {"ops":[...]} from a fixture path and prints one compact JSON array of answers: null for
set/reset, the current origin for get, a bool for is_bg. This replays the identical op stream against the
ContextVar module and compares the arrays element by element.

The port keeps a process-global origin where Python uses a ContextVar. For one sequential stream that is
indistinguishable, which is what this table exercises; a context that forks (a subagent, a thread) would
diverge, so the limitation is recorded here rather than implied away.
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

import tools.skill_provenance as SP  # noqa: E402
import os


def replay(ops):
    out = []
    stack = []
    for op in ops:
        name = op.get("op")
        if name == "set":
            stack.append(SP.set_current_write_origin(op.get("origin")))
            out.append(None)
        elif name == "reset":
            # the harness ignores a reset with an empty stack, so the reference must not run one either
            if stack:
                SP.reset_current_write_origin(stack.pop())
            out.append(None)
        elif name == "get":
            out.append(SP.get_current_write_origin())
        elif name == "is_bg":
            out.append(bool(SP.is_background_review()))
        else:
            raise AssertionError(f"unknown op {name!r} in the fixture")
    return out


def main() -> int:
    got = []
    for line in sys.stdin.read().split(chr(10)):
        line = line.strip()
        if not line:
            continue
        try:
            got.append(json.loads(line).get("out"))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH skill_provenance: unparseable harness row {line!r} ({exc})", file=sys.stderr)
            return 1

    fx = None
    for arg in sys.argv[1:]:
        if arg.endswith(".jsonl") or arg.endswith(".json"):
            fx = arg
    if fx is None:
        fx = "tests/fixtures/skill_provenance.jsonl"
    try:
        with open(fx, encoding="utf-8") as fh:
            ops = []
            for ln in fh.read().split(chr(10)):
                ln = ln.strip()
                if not ln:
                    continue
                # one op per line, the same JSONL the harness walks; a bare {"ops":[...]} object is still
                # accepted so an older single-object fixture does not silently become zero cases
                if ln.startswith("{") and '"ops"' in ln:
                    ops.extend(json.loads(ln)["ops"])
                else:
                    ops.append(json.loads(ln))
    except Exception as exc:
        print(f"MISMATCH skill_provenance: cannot read the fixture this run used ({fx}): {exc}", file=sys.stderr)
        return 1

    want = replay(ops)
    mism = 0
    if len(got) != len(want):
        mism += 1
        print(f"MISMATCH skill_provenance: harness answered {len(got)} ops, the fixture has {len(want)}",
              file=sys.stderr)
    for i, (g, w) in enumerate(zip(got, want)):
        if g != w:
            mism += 1
            op = ops[i] if i < len(ops) else {}
            print(f"MISMATCH op {i} {op}: got={g!r} want={w!r}", file=sys.stderr)

    print(f"ORACLE skill_provenance: {len(want)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
