"""Oracle for the `config_nested` area: hermes_cli/config.py dotted-path helpers vs the C port.

The harness runs a fixed scenario table (set/get/unset/locate over JSON trees) and prints one line per
scenario with the tree, the op, the answer and the resulting document. This lifts the reference functions
themselves out of config.py with ast -- _split_key_path, _greedy_literal_match, _phantom_sibling and the four
navigation helpers -- and replays the same scenarios, so the comparison is against the shipped Python rather
than against a paraphrase of it.

The port reports a refusal through a non-zero rc while the reference raises TypeError/ValueError, so the rc
comparison is "refused or not"; the document comparison is structural, because serialisation order and
integer/float spelling are not behaviour.
"""
import ast
import json
import sys
from pathlib import Path
import os

REF = Path(os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "hermes_cli/config.py"))
WANTED = ("_split_key_path", "_greedy_literal_match", "_phantom_sibling", "_MISSING",
          "_locate_nested", "_get_nested", "_set_nested", "_unset_nested")


def load_reference():
    src = REF.read_text(encoding="utf-8")
    tree = ast.parse(src, filename=str(REF))
    ns = {"re": __import__("re"), "Any": object, "__builtins__": __builtins__}
    picked = {}
    for node in tree.body:
        if isinstance(node, ast.FunctionDef) and node.name in WANTED:
            picked[node.name] = node
        elif isinstance(node, ast.Assign):
            for t in node.targets:
                if isinstance(t, ast.Name) and t.id == "_MISSING":
                    picked["_MISSING"] = node
    missing = [n for n in WANTED if n not in picked]
    if missing:
        raise SystemExit(f"reference is missing {missing}")
    # source order matters: _MISSING is defined before _locate_nested
    order = [n for n in tree.body if any(n is picked[k] for k in picked)]
    module = ast.Module(body=order, type_ignores=[])
    exec(compile(module, str(REF), "exec"), ns)
    return ns


def canon(value):
    """Structural form for comparison: JSON round-trip, so 1 vs 1.0 and key order do not matter."""
    return json.loads(json.dumps(value, sort_keys=True, default=str))


def main() -> int:
    ns = load_reference()
    set_nested, get_nested, unset_nested = ns["_set_nested"], ns["_get_nested"], ns["_unset_nested"]
    locate_nested, split_path, MISSING = ns["_locate_nested"], ns["_split_key_path"], ns["_MISSING"]

    got = []
    for line in sys.stdin.read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            got.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH config_nested: unparseable harness line {line!r} ({exc})", file=sys.stderr)
            return 1

    mism = 0
    graded = 0
    for idx, row in enumerate(got):
        tree = json.loads(row["tree"])
        op = row["op"]
        key = row["key"]
        graded += 1

        want_rc, want_out = 0, tree
        try:
            if op == "set":
                value = json.loads(row.get("value") or "null")
                set_nested(tree, key, value)
            elif op == "get":
                value = get_nested(tree, key)
                want_out = "MISSING" if value is MISSING else value
            elif op == "unset":
                want_removed = unset_nested(tree, key)
            else:
                loc = locate_nested(tree, split_path(key))
                want_out = None if loc is None else loc[2]
        except (TypeError, ValueError, IndexError) as exc:
            want_rc, want_out = "refused", None
            if row.get("rc") == 0:
                mism += 1
                print(f"MISMATCH case {idx} op={op} key={key!r} tree={row['tree']}: "
                      f"reference refuses ({type(exc).__name__}: {exc}) but the port returned rc=0",
                      file=sys.stderr)
                continue
        except Exception as exc:  # a helper blew up: that is a harness defect, not a verdict
            print(f"MISMATCH case {idx}: reference raised unexpectedly {type(exc).__name__}: {exc}",
                  file=sys.stderr)
            mism += 1
            continue

        if op == "unset" and want_rc != "refused":
            # cfg_unset_nested returns whether it removed the key; the reference returns the same bool.
            if bool(row.get("rc")) != bool(want_removed):
                mism += 1
                print(f"MISMATCH case {idx} unset {key!r} tree={row['tree']}: "
                      f"removed got={row.get('rc')!r} want={bool(want_removed)!r}", file=sys.stderr)
                continue
        if want_rc != "refused" and op != "unset" and row.get("rc") != 0:
            mism += 1
            print(f"MISMATCH case {idx} op={op} key={key!r}: reference accepted, port rc={row.get('rc')}",
                  file=sys.stderr)
            continue

        got_out = row.get("out")
        if op == "get" and want_out == "MISSING":
            if got_out != "MISSING":
                mism += 1
                print(f"MISMATCH case {idx} get {key!r}: reference missing, port answered {got_out!r}",
                      file=sys.stderr)
            continue
        if op == "locate" and want_out is None:
            if got_out is not None:
                mism += 1
                print(f"MISMATCH case {idx} locate {key!r}: reference found nothing, port answered {got_out!r}",
                      file=sys.stderr)
            continue
        try:
            got_parsed = json.loads(got_out) if isinstance(got_out, str) else got_out
        except json.JSONDecodeError:
            mism += 1
            print(f"MISMATCH case {idx} op={op}: port emitted non-JSON {got_out!r}", file=sys.stderr)
            continue
        if op in ("set", "unset"):
            a, b = canon(tree), canon(got_parsed)
        else:
            a, b = canon(want_out), canon(got_parsed)
        if a != b:
            mism += 1
            print(f"MISMATCH case {idx} op={op} key={key!r} tree={row['tree']}: got={b!r} want={a!r}",
                  file=sys.stderr)

    print(f"ORACLE config_nested: {graded} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
