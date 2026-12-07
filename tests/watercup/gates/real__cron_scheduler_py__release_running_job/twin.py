"""twin for cron/scheduler.py:release_running_job."""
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
    PY_FN = "release_running_job"
    C_FN = "release_running_job"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_key = getattr(mod, "_inflight_key", None)
        saved_ids = set(getattr(mod, "_running_job_ids", set()) or set())
        saved_owners = dict(getattr(mod, "_running_registration_owners", {}) or {})
        saved_since = dict(getattr(mod, "_running_since", {}) or {})
        try:
            if saved_key is not None:
                mod._inflight_key = lambda job_id, home=None: (str(home or "home"), job_id)
            if hasattr(mod, "_running_job_ids"):
                mod._running_job_ids.clear()
                mod._running_job_ids.add(("home", "j1"))
            if hasattr(mod, "_running_registration_owners"):
                mod._running_registration_owners.clear()
            if hasattr(mod, "_running_since"):
                mod._running_since.clear()
                mod._running_since[("home", "j1")] = 1.0
            self._fn("j1")
            return "gone" if ("home", "j1") not in mod._running_job_ids else "kept"
        finally:
            if saved_key is not None:
                mod._inflight_key = saved_key
            if hasattr(mod, "_running_job_ids"):
                mod._running_job_ids.clear()
                mod._running_job_ids.update(saved_ids)
            if hasattr(mod, "_running_registration_owners"):
                mod._running_registration_owners.clear()
                mod._running_registration_owners.update(saved_owners)
            if hasattr(mod, "_running_since"):
                mod._running_since.clear()
                mod._running_since.update(saved_since)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
