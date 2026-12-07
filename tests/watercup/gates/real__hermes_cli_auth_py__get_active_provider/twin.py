"""twin for hermes_cli/auth.py:get_active_provider."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "get_active_provider"
    C_FN = "get_active_provider"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = getattr(mod, "_load_auth_store", None)
        try:
            if saved_load is not None:
                mod._load_auth_store = lambda: {"active_provider": fx.get("active") or "nous"}
            r = self._fn()
            return str(r)
        finally:
            if saved_load is not None:
                mod._load_auth_store = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
