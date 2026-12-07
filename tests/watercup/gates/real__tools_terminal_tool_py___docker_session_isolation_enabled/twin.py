"""twin for tools/terminal_tool.py:_docker_session_isolation_enabled."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "_docker_session_isolation_enabled"
    C_FN = "_docker_session_isolation_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        if hasattr(mod, "_session_scope"):
            saved["_session_scope"] = getattr(mod, "_session_scope")
        try:
            if "_session_scope" in saved:
                mod._session_scope = lambda: types.SimpleNamespace(docker_session_isolated=False)
            return str(self._fn())
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
