"""twin for agent/models_dev.py:_commit_registry."""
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
    PY_FN = "_commit_registry"
    C_FN = "_commit_registry"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_save = getattr(mod, "_save_disk_cache", None)
        saved_cache = getattr(mod, "_models_dev_cache", None)
        data = fx.get("data") or {"p1": {"models": {}}}
        try:
            if saved_save is not None:
                mod._save_disk_cache = lambda d, etag="": calls.append(d)
            self._fn(data, etag="", where="test")
            return "committed" if getattr(mod, "_models_dev_cache", None) is data and calls else "other"
        finally:
            if saved_save is not None:
                mod._save_disk_cache = saved_save
            if hasattr(mod, "_models_dev_cache"):
                mod._models_dev_cache = saved_cache

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
