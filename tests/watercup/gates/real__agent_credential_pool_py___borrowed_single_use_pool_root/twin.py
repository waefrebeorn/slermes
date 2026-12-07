"""twin for agent/credential_pool.py:_borrowed_single_use_pool_root."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "_borrowed_single_use_pool_root"
    C_FN = "_borrowed_single_use_pool_root"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_g = getattr(mod, "_global_auth_file_path", None)
        saved_guard = getattr(mod, "_guarded_global_root", None)
        try:
            if saved_g is not None:
                mod._global_auth_file_path = lambda: Path("/g/auth.json")
            if saved_guard is not None:
                mod._guarded_global_root = lambda p: p
            r = self._fn()
            return "None" if r is None else "set"
        finally:
            if saved_g is not None:
                mod._global_auth_file_path = saved_g
            if saved_guard is not None:
                mod._guarded_global_root = saved_guard

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
