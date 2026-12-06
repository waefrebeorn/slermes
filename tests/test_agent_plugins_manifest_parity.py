#!/usr/bin/env python3
"""Behavioural parity test: ap_validate_manifest vs LIVE Python _validate_manifest.

Why this is not a water-cup gate: both sides take a plugin ROOT and read ``root/plugin.json`` from disk,
so the input is a directory tree, not an argv value. The water-cup runner cannot supply that, which is
why the existing gate for this function was a non-compiling, literal-cup harness -- and why the C body
sat as a stub that read the JSON and echoed it back.

The stub mattered: it accepted every manifest LIVE Python rejects (bad schema, uppercase or doubled-hyphen
names, non-string fields, bad author/keywords/extensions shapes), so a malformed plugin manifest sailed
through validation.

Method: write each case to ``<tmp>/<case>/plugin.json``, run the C through a tiny driver, run the Python
through the real function, and compare the verdict -- accept/reject, the error TEXT, and the diagnostic
list. Error text is compared because the messages are part of the contract: callers surface them.

Usage: python tests/test_agent_plugins_manifest_parity.py
"""
from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
import tempfile

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))
SCHEMA = "https://agent-plugins.org/schemas/1.0.0/plugin.schema.json"

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
void ap_validate_manifest(const char *root, char *out, size_t n);
int main(int argc,char**argv){
  if(argc<2) return 2;
  static char buf[65536];
  ap_validate_manifest(argv[1], buf, sizeof buf);
  printf("%s\n", buf);
  return 0;
}
"""

CASES: dict[str, object] = {
    "valid_min": {"$schema": SCHEMA, "name": "demo"},
    "valid_full": {"$schema": SCHEMA, "name": "demo-plugin", "version": "1.0",
                   "description": "d", "author": {"name": "a", "email": "e@x"},
                   "keywords": ["k"], "extensions": {"x": {"y": 1}}},
    "valid_single_char": {"$schema": SCHEMA, "name": "a"},
    "unknown_field": {"$schema": SCHEMA, "name": "demo", "bogus": 1},
    "two_unknown": {"$schema": SCHEMA, "name": "demo", "zzz": 1, "aaa": 2},
    "bad_schema": {"$schema": "https://other/1.0", "name": "demo"},
    "no_schema": {"name": "demo"},
    "name_upper": {"$schema": SCHEMA, "name": "Demo"},
    "name_double_dash": {"$schema": SCHEMA, "name": "a--b"},
    "name_dotdot": {"$schema": SCHEMA, "name": "a..b"},
    "name_empty": {"$schema": SCHEMA, "name": ""},
    "name_65": {"$schema": SCHEMA, "name": "a" * 65},
    "name_64": {"$schema": SCHEMA, "name": "a" * 64},
    "name_trailing_dot": {"$schema": SCHEMA, "name": "abc."},
    "name_number": {"$schema": SCHEMA, "name": "123"},
    "version_not_str": {"$schema": SCHEMA, "name": "demo", "version": 1},
    "keywords_not_list": {"$schema": SCHEMA, "name": "demo", "keywords": "x"},
    "keywords_non_str": {"$schema": SCHEMA, "name": "demo", "keywords": ["a", 1]},
    "author_not_obj": {"$schema": SCHEMA, "name": "demo", "author": []},
    "author_bad_key": {"$schema": SCHEMA, "name": "demo", "author": {"x": "y"}},
    "author_non_str": {"$schema": SCHEMA, "name": "demo", "author": {"name": 1}},
    "ext_not_obj": {"$schema": SCHEMA, "name": "demo", "extensions": []},
    "ext_ns_not_obj": {"$schema": SCHEMA, "name": "demo", "extensions": {"ns": "x"}},
}

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from pathlib import Path
from hermes_cli.agent_plugins import _validate_manifest, AgentPluginError
out = {}
for name, root in json.load(sys.stdin).items():
    try:
        _m, d = _validate_manifest(Path(root))
        out[name] = {"ok": True, "diagnostics": [getattr(x, "message", str(x)) for x in d]}
    except AgentPluginError as e:
        out[name] = {"ok": False, "error": str(e)}
    except Exception as e:                      # noqa: BLE001 - report, never crash the comparison
        out[name] = {"ok": False, "error": f"{type(e).__name__}: {e}"}
print(json.dumps(out))
'''


def build_driver(bindir: str) -> str:
    drive_c = os.path.join(bindir, "apv_drv.c")
    exe = os.path.join(bindir, "apv_drv.exe")
    with open(drive_c, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    obj = os.path.join(REPO, "src", "hermes_cli", "agent_plugins.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/hermes_cli/agent_plugins.c first", file=sys.stderr)
        raise SystemExit(2)
    cmd = [CC, drive_c, obj, os.path.join(REPO, "lib", "libjson", "json.c"),
           "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson"), "-D_GNU_SOURCE", "-o", exe]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-2000:], file=sys.stderr)
        raise SystemExit(f"driver build failed (rc={r.returncode})")
    return exe


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    exe = build_driver(bindir)

    tmp = tempfile.mkdtemp(prefix="apv_")
    roots = {}
    try:
        for name, payload in CASES.items():
            d = os.path.join(tmp, name)
            os.makedirs(d, exist_ok=True)
            with open(os.path.join(d, "plugin.json"), "w", encoding="utf-8") as fh:
                json.dump(payload, fh)
            roots[name] = d

        py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(roots),
                            capture_output=True, text=True)
        if not py.stdout.strip():
            print("python side produced nothing:", py.stderr[-1500:], file=sys.stderr)
            return 2
        expected = json.loads(py.stdout)

        mismatches = 0
        for name in CASES:
            c = json.loads(subprocess.run([exe, roots[name]], capture_output=True, text=True).stdout.strip() or "{}")
            p = expected.get(name, {})
            same = (c.get("ok") == p.get("ok")
                    and (c.get("error") or "") == (p.get("error") or "")
                    and sorted(c.get("diagnostics") or []) == sorted(p.get("diagnostics") or []))
            if not same:
                mismatches += 1
                print(f"MISMATCH {name}\n  C ={c}\n  PY={p}")
        print(f"agent_plugins manifest parity: {len(CASES)} cases, {mismatches} mismatches")
        return 1 if mismatches else 0
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    raise SystemExit(main())
