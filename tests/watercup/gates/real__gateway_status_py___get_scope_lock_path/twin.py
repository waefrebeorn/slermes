"""twin for gateway/status.py:_get_scope_lock_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_get_scope_lock_path"
    C_FN = "_get_scope_lock_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_dir = mod._get_lock_dir
        saved_hash = mod._scope_hash
        try:
            mod._get_lock_dir = lambda: Path(fx.get("lock_dir") or "/locks")
            mod._scope_hash = lambda identity: fx.get("scope_hash")
            r = self._fn(fx.get("scope") or "discord", fx.get("identity") or "id1")
            return str(r).replace("\\", "/")
        finally:
            mod._get_lock_dir = saved_dir
            mod._scope_hash = saved_hash

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
