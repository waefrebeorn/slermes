"""twin for cron/scheduler.py:_record_forced_release."""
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
    PY_FN = "_record_forced_release"
    C_FN = "_record_forced_release"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        saved = {k: getattr(mod, k, None) for k in ("_get_hermes_home", "_ensure_cron_dir", "_hermes_now")}
        saved_releases = list(getattr(mod, "_forced_releases", []) or [])
        try:
            if saved.get("_get_hermes_home") is not None:
                mod._get_hermes_home = lambda: td
            if saved.get("_ensure_cron_dir") is not None:
                mod._ensure_cron_dir = lambda p: None
            if saved.get("_hermes_now") is not None:
                mod._hermes_now = lambda: datetime(2026, 1, 2, 3, 4, 5, tzinfo=timezone.utc)
            self._fn(fx.get("job_id") or "j1", fx.get("name") or "JobOne", float(fx.get("age") or 12.34), float(fx.get("allowance") or 5.0))
            entries = list(getattr(mod, "_forced_releases", []) or [])
            return "%d|%s" % (len(entries), entries[-1].get("job_id") if entries else "none")
        finally:
            if hasattr(mod, "_forced_releases"):
                mod._forced_releases[:] = saved_releases
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
