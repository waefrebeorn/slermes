"""Oracle for the `path_security` area: tools/path_security.py vs the C port.

Three helpers, all pure apart from the realpath the reference does itself:

  traversal -> has_traversal_component(path)          Path(...).parts carries ".."
  unsafe    -> has_unsafe_path_chars(path)            C0/DEL/NEL/LS/PS in the text
  within    -> validate_within_dir(path, root)        resolves both sides, then relative_to

The `within` cases are materialised here exactly as the harness materialises them (root directory, the
parent of the relative path, then the file), so the comparison is between two runs over the same shape of
tree rather than between a run and an assumption. Control characters are written raw in the fixture: the
harness splits ops on the first space, so the case only needs to be free of spaces and newlines.
"""
import json
import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

import tools.path_security as PS  # noqa: E402
import os


def materialise(root: str, rel: str) -> Path:
    r = Path(root)
    r.mkdir(parents=True, exist_ok=True)
    full = r / rel
    parent = full if not rel.endswith("/") else full
    try:
        parent.parent.mkdir(parents=True, exist_ok=True)
    except OSError:
        pass
    try:
        if not full.is_dir():
            full.write_text("x", encoding="utf-8")
    except OSError:
        pass
    return full


def main() -> int:
    rows = []
    # Read bytes, not text: the unsafe-chars cases carry non-ASCII (NEL/LS/PS), and the default Windows
    # console encoding would mangle them before json could see the code points.
    raw = sys.stdin.buffer.read().decode("utf-8", "surrogateescape") if hasattr(sys.stdin, "buffer") else sys.stdin.read()
    # split on newline only: str.splitlines() also breaks on NEL/LS/PS, which are exactly the characters
    # these cases are about, and it would cut their JSON in half.
    for line in raw.split(chr(10)):
        line = line.rstrip("\r")
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH path_security: unparseable line {line!r} ({exc})", file=sys.stderr)
            return 1

    # specs in fixture order, for pairing with the harness rows that do not echo them
    fx = Path("tests/fixtures/path_security.jsonl")
    within_specs = []
    if fx.exists():
        for ln in fx.read_text(encoding="utf-8").split(chr(10)):
            if ln.startswith("within "):
                within_specs.append(ln[len("within "):])
    within_idx = 0

    mism = 0
    graded = 0
    sandbox = Path(tempfile.mkdtemp(prefix="psec_"))
    try:
        for row in rows:
            op = row.get("op")
            graded += 1

            if op == "traversal":
                path = row.get("in") or ""
                want = bool(PS.has_traversal_component(path))
                got = bool(row.get("has"))
                if got != want:
                    mism += 1
                    print(f"MISMATCH traversal {path!r}: got={got} want={want}", file=sys.stderr)

            elif op == "unsafe":
                path = row.get("in") or ""
                want = bool(PS.has_unsafe_path_chars(path))
                got = bool(row.get("has"))
                if got != want:
                    mism += 1
                    print(f"MISMATCH unsafe {path!r}: got={got} want={want}", file=sys.stderr)

            elif op == "within":
                # the harness emits only the materialised path, so pair rows with the fixture's specs in order
                if within_idx >= len(within_specs):
                    mism += 1
                    print("MISMATCH within: more rows than specs", file=sys.stderr)
                    continue
                spec = within_specs[within_idx]
                within_idx += 1
                root_s, _, rel = spec.partition(" | ")
                if not rel:
                    mism += 1
                    print(f"MISMATCH within: harness row carries no '{root_s}' | relpath pair", file=sys.stderr)
                    continue
                # mirror the harness layout inside a sandbox so the oracle never writes into the repo
                root = sandbox / root_s.replace("../", "up_").replace("/", "_")
                full = materialise(str(root), rel)
                want = PS.validate_within_dir(full, root) is None
                got = bool(row.get("safe"))
                if got != want:
                    mism += 1
                    err = PS.validate_within_dir(full, root)
                    print(f"MISMATCH within {root_s} | {rel}: got safe={got} want safe={want} "
                          f"(reference: {err!r})", file=sys.stderr)

            else:
                mism += 1
                print(f"MISMATCH path_security: unknown op {op!r}", file=sys.stderr)
    finally:
        shutil.rmtree(sandbox, ignore_errors=True)

    print(f"ORACLE path_security: {graded} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
