"""twin for cron/jobs.py:_ensure_croniter."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_ensure_croniter"
    C_FN = "cronjobs_ensure_croniter_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_has = mod.HAS_CRONITER
        saved_retry = mod._croniter_retry_at
        saved_mod = sys.modules.get("croniter")
        try:
            mod.HAS_CRONITER = None if fx.get("has") == -1 else bool(fx.get("has"))
            mod._croniter_retry_at = float(fx.get("retry", 0))
            if not fx.get("import_ok"):
                sys.modules["croniter"] = None
            import time as _tmod
            saved_mono = _tmod.monotonic
            try:
                _tmod.monotonic = lambda: float(fx.get("now", 0))
                r = self._fn()
            finally:
                _tmod.monotonic = saved_mono
            has_out = -1 if mod.HAS_CRONITER is None else (1 if mod.HAS_CRONITER else 0)
            return "%d:%g:%d" % (has_out, mod._croniter_retry_at, 1 if r else 0)
        finally:
            mod.HAS_CRONITER = saved_has
            mod._croniter_retry_at = saved_retry
            if saved_mod is None:
                sys.modules.pop("croniter", None)
            else:
                sys.modules["croniter"] = saved_mod

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
