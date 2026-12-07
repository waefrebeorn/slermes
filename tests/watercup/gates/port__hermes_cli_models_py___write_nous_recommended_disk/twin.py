"""twin for hermes_cli/models.py:_write_nous_recommended_disk."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_write_nous_recommended_disk"
    C_FN = "_write_nous_recommended_disk"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        cache_file = td / "nous_recommended_cache.json"
        saved_path = getattr(mod, "_nous_recommended_disk_path", None)
        try:
            if saved_path is not None:
                mod._nous_recommended_disk_path = lambda: cache_file
            self._fn(fx.get("base") or "base1", fx.get("data") or {"x": 1})
            blob = json.loads(cache_file.read_text()) if cache_file.exists() else {}
            return "written" if "base1" in blob else "missing"
        finally:
            if saved_path is not None:
                mod._nous_recommended_disk_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
