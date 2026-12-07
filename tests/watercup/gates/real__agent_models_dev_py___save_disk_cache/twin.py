"""twin for agent/models_dev.py:_save_disk_cache."""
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
    PY_FN = "_save_disk_cache"
    C_FN = "_save_disk_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp()) / "cache.json"
        calls = []
        saved_cp = getattr(mod, "_get_cache_path", None)
        saved_aw = getattr(mod, "atomic_json_write", None)
        try:
            if saved_cp is not None:
                mod._get_cache_path = lambda: td
            if saved_aw is not None:
                mod.atomic_json_write = lambda path, data, indent=None, separators=None: calls.append(str(path))
            self._fn(fx.get("data") or {"p1": {}}, etag="")
            return "saved" if calls else "silent"
        finally:
            if saved_cp is not None:
                mod._get_cache_path = saved_cp
            if saved_aw is not None:
                mod.atomic_json_write = saved_aw

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
