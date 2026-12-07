"""twin for agent/models_dev.py:fetch_models_dev."""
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
    PY_FN = "fetch_models_dev"
    C_FN = "fetch_models_dev"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cache = getattr(mod, "_models_dev_cache", None)
        saved_load = getattr(mod, "_load_disk_cache", None)
        try:
            if hasattr(mod, "_models_dev_cache"):
                mod._models_dev_cache = {}
            if saved_load is not None:
                mod._load_disk_cache = lambda: {}
            r = self._fn(allow_network=False)
            return "count:%d" % len(r) if isinstance(r, dict) else str(r)
        finally:
            if hasattr(mod, "_models_dev_cache"):
                mod._models_dev_cache = saved_cache
            if saved_load is not None:
                mod._load_disk_cache = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
