"""twin for agent/models_dev.py:_disk_cache_age_seconds."""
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
    PY_FN = "_disk_cache_age_seconds"
    C_FN = "_disk_cache_age_seconds"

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
            return "None" if r is None else str(r)[:20]
        finally:
            if saved_cp is not None:
                mod._get_cache_path = saved_cp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
