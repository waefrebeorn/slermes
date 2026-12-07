"""twin for cron/scheduler.py:get_running_job_ids."""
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
    PY_FN = "get_running_job_ids"
    C_FN = "get_running_job_ids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_ids = set(getattr(mod, "_running_job_ids", set()) or set())
        saved_owners = dict(getattr(mod, "_running_fire_owners", {}) or {})
        try:
            if hasattr(mod, "_running_job_ids"):
                mod._running_job_ids.clear()
                mod._running_job_ids.update({("home", "j1")})
            if hasattr(mod, "_running_fire_owners"):
                mod._running_fire_owners.clear()
                mod._running_fire_owners[("home", "j2")] = {99: ("owner1", "/home")}
            return ",".join(sorted(str(x) for x in self._fn()))
        finally:
            if hasattr(mod, "_running_job_ids"):
                mod._running_job_ids.clear()
                mod._running_job_ids.update(saved_ids)
            if hasattr(mod, "_running_fire_owners"):
                mod._running_fire_owners.clear()
                mod._running_fire_owners.update(saved_owners)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
