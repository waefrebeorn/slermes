"""twin for agent/model_metadata.py:_save_model_metadata_disk_cache."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_save_model_metadata_disk_cache"
    C_FN = "_save_model_metadata_disk_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _td = tempfile.mkdtemp()
        _target = Path(_td) / "cache.json"
        mod = self._mod
        saved = getattr(mod, "_get_model_metadata_cache_path", None)
        try:
            if saved is not None:
                mod._get_model_metadata_cache_path = lambda: _target
            r = self._fn(fx.get("data") or {"a": {"context_length": 5}})
            return "returned" if r is None else "value"
        finally:
            if saved is not None:
                mod._get_model_metadata_cache_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
