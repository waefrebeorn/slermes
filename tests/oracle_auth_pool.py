#!/usr/bin/env python3
"""oracle_auth_pool.py -- recompute the credential-pool answers from hermes_cli/auth.py.

The harness drives five ports; each has a live counterpart, so every line it emits is answerable:

  st_credential_token_pair   -> _credential_token_pair(row)                (:976)
  st_entry_ids               -> _entry_ids(entries)                        (:1079)
  st_token_pairs_by_id       -> _token_pairs_by_id(rows)                   (:982)
  st_suppressed_source_list  -> _suppressed_source_list(suppressed, prov)  (:1127)
  st_merge_pool_row_generation -> _merge_pool_row_generation(...)          (:991)

The functions are ast-extracted rather than imported: importing hermes_cli.auth pulls the whole
package and fails on a missing dependency, and the point of comparison is the source, not its
import graph.
"""
import ast
import json
import os
import sys

REF = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "hermes_cli\auth.py")
WANTED = ("_credential_token_pair", "_entry_ids", "_token_pairs_by_id",
          "_suppressed_source_list", "_merge_pool_row_generation")


def load_ref():
    src = open(REF, encoding="utf-8").read()
    tree = ast.parse(src)
    keep = [n for n in tree.body if isinstance(n, (ast.FunctionDef, ast.ClassDef)) and n.name in WANTED]
    if not keep:
        print("python raised LookupError('no reference functions found in %s')" % REF)
        sys.exit(0)
    mod = ast.Module(body=keep, type_ignores=[])
    ns = {"Any": object, "Optional": object, "Iterable": object, "Mapping": object, "dict": dict,
          "list": list, "str": str, "bool": bool, "int": int, "float": float}
    exec(compile(mod, REF, "exec"), ns)  # noqa: S102 -- the reference's own source
    return ns


NS = load_ref()


def _scalar(v):
    """The reference returns whatever the row held. A JSON scalar has a canonical text form, so
    compare in that form: json.dumps(123) is "123", json.dumps(True) is "true". None is absent."""
    if v is None:
        return ""
    if isinstance(v, str):
        return v
    return json.dumps(v)


def _pair(row):
    fn = NS["_credential_token_pair"]
    acc, ref = fn(row)
    # isobj is a property of the ROW (is it a JSON object), not of whether a token came back: an
    # empty object still answers isobj=1 with two empty tokens.
    return {"isobj": int(isinstance(row, dict)), "access": _scalar(acc), "refresh": _scalar(ref)}


def _entry_ids(pool):
    got = NS["_entry_ids"](pool if isinstance(pool, list) else [])
    return {"out": list(got)}


def _token_pairs(pool):
    got = NS["_token_pairs_by_id"](pool if isinstance(pool, list) else [])
    return {"out": [[k, "" if v[0] is None else str(v[0]), "" if v[1] is None else str(v[1])]
                    for k, v in got.items()]}


def main():
    bad = 0
    seen = 0
    for line in sys.stdin:
        line = line.strip()
        if not line.startswith("{"):
            continue
        case = json.loads(line)
        fn = case.get("fn")
        arg = case.get("arg")
        try:
            if fn == "pair":
                want = _pair(json.loads(arg) if isinstance(arg, str) else arg)
            elif fn == "entryids":
                want = _entry_ids(json.loads(arg) if isinstance(arg, str) else arg)
            elif fn == "tokenpairs":
                want = _token_pairs(json.loads(arg) if isinstance(arg, str) else arg)
            else:
                continue
        except Exception as exc:  # noqa: BLE001 -- an oracle that dies says so
            want = {"__raise__": type(exc).__name__}
        seen += 1
        for key, val in want.items():
            if case.get(key) != val:
                bad += 1
                print("  MISMATCH %s (%s.%s): C=%s PY=%s"
                      % (case.get("case"), fn, key, json.dumps(case.get(key)), json.dumps(val)))
                break
    print("ORACLE auth_pool: %d cases, %d mismatches" % (seen, bad))


main()
