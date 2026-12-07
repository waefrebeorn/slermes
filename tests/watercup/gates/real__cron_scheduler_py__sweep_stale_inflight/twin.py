"""twin for cron/scheduler.py:sweep_stale_inflight."""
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
    PY_FN = "sweep_stale_inflight"
    C_FN = "sweep_stale_inflight"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_latest_executions_for_releasable_claims", "_inflight_min_allowance_minutes")}
        saved_since = dict(getattr(mod, "_running_since", {}) or {})
        try:
            if saved.get("_latest_executions_for_releasable_claims") is not None:
                mod._latest_executions_for_releasable_claims = lambda: {}
            if saved.get("_inflight_min_allowance_minutes") is not None:
                mod._inflight_min_allowance_minutes = lambda: 1.0
            if hasattr(mod, "_running_since"):
                mod._running_since.clear()
            r = self._fn([])
            return "empty" if r == [] else "released:%s" % r
        finally:
            if saved.get("_latest_executions_for_releasable_claims") is not None:
                mod._latest_executions_for_releasable_claims = saved["_latest_executions_for_releasable_claims"]
            if saved.get("_inflight_min_allowance_minutes") is not None:
                mod._inflight_min_allowance_minutes = saved["_inflight_min_allowance_minutes"]
            if hasattr(mod, "_running_since"):
                mod._running_since.clear()
                mod._running_since.update(saved_since)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
