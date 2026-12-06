"""Oracle for the `auth_qwen` area: hermes_cli/auth_qwen.py file/env behaviour vs the C port.

The harness exercises the four things in that module that are not HTTP: the credential path, the base-URL
normalisation, the token-expiry predicate and the read/save round trip. The expiry predicate and the base-URL
helper are lifted from the reference by ast (with time.time seamed to the row's `now`, because the predicate is
the only place the module touches the clock). The read/save cases are graded by applying the reference's own
logic to the bytes the harness actually wrote, so the file handling is compared against real files rather than
against an assumption about them.

DEFAULT_QWEN_BASE_URL and the refresh skew are read out of auth_constants.py with a regex: importing it pulls
httpx and the auth package.
"""
import ast
import json
import re
import sys
from pathlib import Path
import os

REF = Path(os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "hermes_cli/auth_qwen.py"))
CONST = Path(os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "hermes_cli/auth_constants.py"))
def constants():
    src = CONST.read_text(encoding="utf-8")
    base = re.search(r'^DEFAULT_QWEN_BASE_URL\s*=\s*"([^"]*)"', src, re.M)
    skew = re.search(r'^QWEN_ACCESS_TOKEN_REFRESH_SKEW_SECONDS\s*=\s*(\d+)', src, re.M)
    if not (base and skew):
        raise SystemExit("auth_constants.py no longer defines the qwen constants this oracle needs")
    return base.group(1), int(skew.group(1))


def reference_functions():
    src = REF.read_text(encoding="utf-8")
    tree = ast.parse(src, filename=str(REF))
    wanted = {"_qwen_access_token_is_expiring", "_qwen_base_url"}
    nodes = [n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name in wanted]
    if len(nodes) != len(wanted):
        raise SystemExit(f"reference no longer defines {sorted(wanted)} at module level")
    ns = {"os": __import__("os"), "time": __import__("time"), "Any": object,
          "DEFAULT_QWEN_BASE_URL": constants()[0], "QWEN_ACCESS_TOKEN_REFRESH_SKEW_SECONDS": constants()[1],
          "__builtins__": __builtins__}
    exec(compile(ast.Module(body=nodes, type_ignores=[]), str(REF), "exec"), ns)
    return ns


def read_reference(path: Path):
    """The reference's read: utf-8-sig, json.loads, must be a dict. Returns (ok, payload, err_class)."""
    if not path.exists():
        return False, None, "not_found"
    try:
        data = json.loads(path.read_text(encoding="utf-8-sig"))
    except Exception:
        return False, None, "read_failed"
    if not isinstance(data, dict):
        return False, None, "invalid"
    return True, data, "none"


def main() -> int:
    ns = reference_functions()
    is_expiring = ns["_qwen_access_token_is_expiring"]
    base_url_fn = ns["_qwen_base_url"]
    default_base, default_skew = constants()

    rows = []
    for line in sys.stdin.read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH auth_qwen: unparseable harness line {line!r} ({exc})", file=sys.stderr)
            return 1

    mism = 0
    graded = 0

    for row in rows:
        fam = row.get("family")
        case = row.get("case", fam)
        graded += 1

        if fam == "path":
            # Path.home() / ".qwen" / "oauth_creds.json" -- the port takes the home it was handed.
            want = str(Path(row.get("home", "/home/u")) / ".qwen" / "oauth_creds.json")
            got = row.get("out")
            # The reference builds the path with pathlib, so on Windows it renders with backslashes while the
            # port joins with '/'. Both name the same file, and a separator difference is not behaviour.
            if isinstance(got, str) and got.replace("\\", "/") == want.replace("\\", "/"):
                got = want
            if got != want:
                mism += 1
                print(f"MISMATCH path: got={got!r} want={want!r}", file=sys.stderr)

        elif fam == "base_url":
            # NOTE: HERMES_QWEN_BASE_URL is set per case, and popped for the absent-variable case.
            env = row.get("env")
            if env is None:
                # os.getenv(..., "") with the variable ABSENT: the reference cannot see the key at all.
                ns["os"].environ.pop("HERMES_QWEN_BASE_URL", None)
            else:
                ns["os"].environ["HERMES_QWEN_BASE_URL"] = env
            want = base_url_fn()
            if row.get("out") != want:
                mism += 1
                print(f"MISMATCH base_url {case} env={env!r}: got={row.get('out')!r} want={want!r}",
                      file=sys.stderr)

        elif fam == "expiring":
            now = float(row.get("now", 0.0))
            real = ns["time"].time
            ns["time"].time = lambda: now
            try:
                want = is_expiring(row.get("expiry"), int(row.get("skew", default_skew)))
            finally:
                ns["time"].time = real
            got = bool(row.get("ret"))
            if got != want:
                mism += 1
                print(f"MISMATCH expiring {case} expiry={row.get('expiry')!r} skew={row.get('skew')!r} "
                      f"now={now}: got={got} want={want}", file=sys.stderr)

        elif fam == "read":
            files = {"bom": ".testbin/qwen_bom.json", "bad_json": ".testbin/qwen_bad.json",
                     "not_object": ".testbin/qwen_array.json", "missing": ".testbin/qwen_missing.json"}
            ok, payload, err_class = read_reference(Path(files[case]))
            if bool(row.get("ok")) != ok:
                mism += 1
                print(f"MISMATCH read {case}: port ok={row.get('ok')} want={ok}", file=sys.stderr)
            if (row.get("err_class") or "none") != err_class:
                mism += 1
                print(f"MISMATCH read {case}: port err_class={row.get('err_class')!r} want={err_class!r}",
                      file=sys.stderr)
            if ok and payload is not None:
                got_fields = row.get("fields")
                if json.loads(json.dumps(got_fields, sort_keys=True)) != json.loads(
                        json.dumps(payload, sort_keys=True)):
                    mism += 1
                    print(f"MISMATCH read {case}: port fields={got_fields!r} want={payload!r}",
                          file=sys.stderr)

        elif fam == "save":
            # _save_private_json writes JSON; the harness then reads it back through the port.
            path = Path(".testbin/qwen_saved/creds.json")
            ok, payload, _ = read_reference(path)
            if not ok:
                mism += 1
                print(f"MISMATCH save {case}: no readable JSON at {path}", file=sys.stderr)
                continue
            if row.get("read_ok") != 1:
                mism += 1
                print(f"MISMATCH save {case}: round-trip read failed", file=sys.stderr)
            want_token = str(payload.get("access_token", "") or "")
            if row.get("access_token") != want_token:
                mism += 1
                print(f"MISMATCH save {case}: access_token got={row.get('access_token')!r} "
                      f"want={want_token!r}", file=sys.stderr)
            if payload.get("expiry_date") != 42:
                mism += 1
                print(f"MISMATCH save {case}: expiry_date got={payload.get('expiry_date')!r} want=42",
                      file=sys.stderr)

        else:
            mism += 1
            print(f"MISMATCH auth_qwen: unknown family {fam!r}", file=sys.stderr)

    print(f"ORACLE auth_qwen: {graded} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
