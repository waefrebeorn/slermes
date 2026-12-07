"""twin for hermes_cli/auth.py:invalidate_nous_auth_status_cache."""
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
    PY_FN = "invalidate_nous_auth_status_cache"
    C_FN = "invalidate_nous_auth_status_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cache = getattr(mod, "_nous_auth_status_cache", None)
        had = hasattr(mod, "_nous_auth_status_cache")
        try:
            if had:
                mod._nous_auth_status_cache = {"x": 1}
            self._fn()
            return "cleared" if getattr(mod, "_nous_auth_status_cache", "missing") is None else "other"
        finally:
            if had:
                mod._nous_auth_status_cache = saved_cache

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
