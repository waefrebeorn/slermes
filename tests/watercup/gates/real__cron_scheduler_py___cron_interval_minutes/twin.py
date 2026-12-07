"""twin for cron/scheduler.py:_cron_interval_minutes."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_cron_interval_minutes"
    C_FN = "_cron_interval_minutes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = dict(getattr(mod, "_cron_interval_cache", {}) or {})
        try:
            if hasattr(mod, "_cron_interval_cache"):
                mod._cron_interval_cache.clear()
                mod._cron_interval_cache[fx.get("expr") or "*/5 * * * *"] = 5.0
            return str(self._fn(fx.get("expr") or "*/5 * * * *"))
        finally:
            if hasattr(mod, "_cron_interval_cache"):
                mod._cron_interval_cache.clear()
                mod._cron_interval_cache.update(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
