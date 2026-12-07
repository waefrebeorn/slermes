"""twin for cron/scheduler.py:get_inflight_guard_stats."""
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
    PY_FN = "get_inflight_guard_stats"
    C_FN = "get_inflight_guard_stats"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_running_job_ids", "_running_since", "_forced_releases", "_forced_release_count")}
        try:
            if hasattr(mod, "_running_job_ids"):
                mod._running_job_ids.clear()
                mod._running_job_ids.update({("home", "j1"), ("home", "j2")})
            if hasattr(mod, "_running_since"):
                mod._running_since.clear()
            if hasattr(mod, "_forced_releases"):
                mod._forced_releases[:] = []
            if hasattr(mod, "_forced_release_count"):
                mod._forced_release_count = 3
            r = self._fn()
            return "%s|%s" % (",".join(r.get("running") or []), r.get("forced_releases"))
        finally:
            if saved.get("_running_job_ids") is not None:
                mod._running_job_ids.clear()
                mod._running_job_ids.update(saved["_running_job_ids"])
            if saved.get("_running_since") is not None:
                mod._running_since.clear()
                mod._running_since.update(saved["_running_since"])
            if saved.get("_forced_releases") is not None:
                mod._forced_releases[:] = saved["_forced_releases"]
            if saved.get("_forced_release_count") is not None:
                mod._forced_release_count = saved["_forced_release_count"]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
