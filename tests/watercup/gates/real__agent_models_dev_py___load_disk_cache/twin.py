"""twin for agent/models_dev.py:_load_disk_cache."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "_load_disk_cache"
    C_FN = "_load_disk_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp()) / "missing.json"
        saved_cp = getattr(mod, "_get_cache_path", None)
        try:
            if saved_cp is not None:
                mod._get_cache_path = lambda: td
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, dict) else str(r)
        finally:
            if saved_cp is not None:
                mod._get_cache_path = saved_cp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
