"""twin for agent/models_dev.py:_mark_stale_cache_grace."""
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
    PY_FN = "_mark_stale_cache_grace"
    C_FN = "_mark_stale_cache_grace"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_t = getattr(mod, "_models_dev_cache_time", None)
        try:
            if hasattr(mod, "_models_dev_cache_time"):
                mod._models_dev_cache_time = 0
            self._fn()
            return "forward" if getattr(mod, "_models_dev_cache_time", 0) > 0 else "stuck"
        finally:
            if hasattr(mod, "_models_dev_cache_time"):
                mod._models_dev_cache_time = saved_t

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
