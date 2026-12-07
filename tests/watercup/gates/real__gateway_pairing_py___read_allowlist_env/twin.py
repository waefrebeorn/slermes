"""twin for gateway/pairing.py:_read_allowlist_env."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "_read_allowlist_env"
    C_FN = "_read_allowlist_env"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("gateway.platforms._shared")
        stub.get_scoped_secret = lambda name: ""
        saved = sys.modules.get("gateway.platforms._shared")
        try:
            sys.modules["gateway.platforms._shared"] = stub
            try:
                r = self._fn(fx.get("env_var") or "X_ALLOWLIST")
                return str(r or "")
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is None:
                sys.modules.pop("gateway.platforms._shared", None)
            else:
                sys.modules["gateway.platforms._shared"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
