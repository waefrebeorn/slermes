"""twin for agent/models_dev.py:_quarantine_corrupt_cache."""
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
    PY_FN = "_quarantine_corrupt_cache"
    C_FN = "_quarantine_corrupt_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        cache_file = td / "cache.json"
        cache_file.write_text("{}")
        saved_ce = getattr(mod, "_clear_etag", None)
        try:
            if saved_ce is not None:
                mod._clear_etag = lambda: None
            r = self._fn(cache_file)
            quarantined = (td / "cache.json.corrupt").exists() if hasattr(cache_file, "with_suffix") else False
            return "renamed" if quarantined else "missing:%s" % [p.name for p in td.iterdir()]
        finally:
            if saved_ce is not None:
                mod._clear_etag = saved_ce

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
