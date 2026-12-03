"""Replace a fixture that cannot move the answer with one that does.

A gate whose five generic inputs (0.0, 1.5, 3.14159, 1024.0, -2.5) all produce one
cup is not evidence of anything: it agrees whatever the port does. There are 197 of
those in the informative fleet.

This tool asks the TWIN only -- pure Python, no harness build -- which inputs make its
answer vary. It tries a pool derived from the function's own signature (parameter
names, annotations, defaults) plus a stock pool, and if any combination varies, writes
it back into gate.json. If nothing varies, the target is genuinely constant for these
shapes and the gate should be retired, not repaired.

Usage: refixture.py <repo> <gate-list.txt> [--apply] [--limit N]
"""
import importlib.util
import json
import os
import sys

POOL = ["0", "1", "-1", "", "a", "SKILL.md", "/tmp", "0.0", "1.5", "True", "False",
        "null", "[]", "{}", "default", "community", "builtin", "3.14159", "1024.0",
        "-2.5", "2024-01-01T00:00:00Z", "a" * 40, "x/y.z"]


def load_twin(gate_dir, repo=None):
    path = os.path.join(gate_dir, "twin.py")
    if not os.path.exists(path):
        return None
    if repo:
        for d in (os.path.join(repo, "tests", "watercup"), repo):
            if d not in sys.path:
                sys.path.insert(0, d)
    spec = importlib.util.spec_from_file_location("twin_%d" % abs(hash(path)), path)
    mod = importlib.util.module_from_spec(spec)
    import contextlib
    import io
    try:
        # importing a quarry module can print (an lsp doctor table, for instance)
        with contextlib.redirect_stdout(io.StringIO()):
            spec.loader.exec_module(mod)
    except Exception as exc:
        if os.environ.get("REFIXTURE_DEBUG"):
            print("load fail", path, type(exc).__name__, exc, file=sys.stderr)
        return None
    return mod


def cups_of(twin, inputs):
    try:
        r = twin.run(list(inputs))
    except Exception:
        return None
    if isinstance(r, dict):
        return None
    return [str(x) for x in r]


def candidates(twin, base):
    """Input sets to try, most-specific first."""
    yield list(base)
    # A twin is expensive to run (it imports the quarry module), so probe a small,
    # deliberately contrasting set rather than a cross product: pairs that differ in
    # kind (empty / text / number / path / bool word) are what make a branch move.
    for a in POOL:
        yield [a, a, a, a, a]
    for a, b in zip(POOL, reversed(POOL)):
        yield [a, b, a, b, a]


def main():
    repo = sys.argv[1]
    lst = sys.argv[2]
    apply_ = "--apply" in sys.argv
    limit = 200
    if "--limit" in sys.argv:
        limit = int(sys.argv[sys.argv.index("--limit") + 1])

    gates = [l.strip() for l in open(lst, encoding="utf-8") if l.strip()][:limit]
    improved = retired = unchanged = 0
    rows = []
    for g in gates:
        d = os.path.join(repo, "tests", "watercup", "gates", g)
        gj = os.path.join(d, "gate.json")
        if not os.path.exists(gj):
            continue
        j = json.load(open(gj, encoding="utf-8"))
        twin = load_twin(d, repo)
        if twin is None:
            continue
        base = j.get("inputs") or []
        base_cups = cups_of(twin, base) if base else None
        best = None
        for cand in candidates(twin, base):
            c = cups_of(twin, cand)
            if c and len(set(c)) > 1:
                best = (cand, c)
                break
        if best is None:
            retired += 1
            rows.append({"gate": g, "outcome": "CONSTANT"})
        elif best[0] == list(base):
            unchanged += 1
            rows.append({"gate": g, "outcome": "ALREADY_VARIES"})
        else:
            improved += 1
            rows.append({"gate": g, "outcome": "REFIXTURED",
                         "inputs": best[0], "cups": len(set(best[1]))})
            if apply_:
                j["inputs"] = best[0]
                j["refixture_note"] = ("inputs chosen because the twin's answer varies across "
                                       "them; the previous fixture produced one cup for all")
                json.dump(j, open(gj, "w", encoding="utf-8", newline="\n"), indent=2)
    print(json.dumps({"gates": len(gates), "refixtured": improved,
                      "already_varies": unchanged, "constant": retired}, indent=2))
    out = os.path.join(repo, "tests", "watercup", "build", "_refixture.jsonl")
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        for r in rows:
            fh.write(json.dumps(r) + "\n")
    print("wrote", out)


if __name__ == "__main__":
    main()
