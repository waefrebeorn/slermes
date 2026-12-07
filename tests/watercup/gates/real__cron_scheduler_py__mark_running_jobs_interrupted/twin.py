"""twin for cron/scheduler.py:mark_running_jobs_interrupted."""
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
    PY_FN = "mark_running_jobs_interrupted"
    C_FN = "mark_running_jobs_interrupted"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_restart_safe_waiter_job_ids", "_running_fire_owners")}
        try:
            if saved.get("_restart_safe_waiter_job_ids") is not None:
                mod._restart_safe_waiter_job_ids.clear()
            if saved.get("_running_fire_owners") is not None:
                saved_owners = dict(mod._running_fire_owners)
                mod._running_fire_owners.clear()
            r = self._fn(fx.get("reason") or "shutdown")
            return "empty" if r == [] else "marked:%s" % r
        finally:
            if saved.get("_restart_safe_waiter_job_ids") is not None:
                mod._restart_safe_waiter_job_ids.update(saved["_restart_safe_waiter_job_ids"])
            if saved.get("_running_fire_owners") is not None:
                mod._running_fire_owners.update(saved_owners)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
