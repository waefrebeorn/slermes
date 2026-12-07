"""twin for tools/registry.py:_save_discovery_cache."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "_save_discovery_cache"
    C_FN = "_save_discovery_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        cache_file = td / "cache.json"
        saved_path = getattr(mod, "_discovery_cache_path", None)
        try:
            if saved_path is not None:
                mod._discovery_cache_path = lambda: cache_file
            self._fn(fx.get("data") or {})
            return "exists:%s" % cache_file.exists()
        finally:
            if saved_path is not None:
                mod._discovery_cache_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
