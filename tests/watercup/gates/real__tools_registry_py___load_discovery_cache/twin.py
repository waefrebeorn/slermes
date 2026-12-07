"""twin for tools/registry.py:_load_discovery_cache."""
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
    PY_FN = "_load_discovery_cache"
    C_FN = "_load_discovery_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        cache_file = td / "cache.json"
        cache_file.write_text(json.dumps({"a": 1}))
        saved_path = getattr(mod, "_discovery_cache_path", None)
        try:
            if saved_path is not None:
                mod._discovery_cache_path = lambda: cache_file
            r = self._fn()
            return "keys:%s" % (len(r) if isinstance(r, dict) else str(type(r).__name__))
        finally:
            if saved_path is not None:
                mod._discovery_cache_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
