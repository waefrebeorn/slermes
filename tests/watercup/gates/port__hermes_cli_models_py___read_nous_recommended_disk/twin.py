"""twin for hermes_cli/models.py:_read_nous_recommended_disk."""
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
    PY_FN = "_read_nous_recommended_disk"
    C_FN = "_read_nous_recommended_disk"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf, time as _time
        td = Path(_tf.mkdtemp())
        cache_file = td / "nous_recommended_cache.json"
        cache_file.write_text(json.dumps({"base1": {"data": {"x": 1}, "ts": _time.time()}}))
        saved_path = getattr(mod, "_nous_recommended_disk_path", None)
        try:
            if saved_path is not None:
                mod._nous_recommended_disk_path = lambda: cache_file
            r = self._fn(fx.get("base") or "base1")
            if r is None:
                return "miss"
            data, age = r
            return "hit" if isinstance(data, dict) and data.get("x") == 1 and 0 <= age < 60 else "other"
        finally:
            if saved_path is not None:
                mod._nous_recommended_disk_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
