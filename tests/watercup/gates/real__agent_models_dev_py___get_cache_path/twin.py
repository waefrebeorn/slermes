"""twin for agent/models_dev.py:_get_cache_path."""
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
    PY_FN = "_get_cache_path"
    C_FN = "_get_cache_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        saved_hp = getattr(mod, "_hermes_path", None)
        try:
            if saved_hp is not None:
                mod._hermes_path = lambda name: td / name
            r = str(self._fn()).replace("\\", "/")
            return "ok" if r.endswith("models_dev_cache.json") else "other:%s" % r
        finally:
            if saved_hp is not None:
                mod._hermes_path = saved_hp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
