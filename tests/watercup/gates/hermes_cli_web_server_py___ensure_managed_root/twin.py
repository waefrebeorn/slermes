"""twin for hermes_cli/web_server.py:_ensure_managed_root.

The live returns the resolved Path (or raises HTTPException(500)); the C port
returns 0/-1. The twin maps success to 0 and the 500 raise to -1 so the cup
compares the status contract the C harness builds.
"""
import os
import sys

from watercup_twin_runtime import TwinBase

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
_NS = None


def _load():
    global _NS
    if _NS is None:
        if QUARRY not in sys.path:
            sys.path.insert(0, QUARRY)
        from hermes_cli import web_server_files as m
        _NS = m
    return _NS


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_files.py"
    PY_FN = "_ensure_managed_root"
    C_FN = "ws_ensure_managed_root"

    def call(self, inp, inputs, idx=0):
        from fastapi.exceptions import HTTPException
        try:
            _load()._ensure_managed_root(inp)
            return 0
        except HTTPException as e:
            if e.status_code == 500:
                return -1
            raise

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
