"""twin for cron/scheduler.py:create_job_with_scheduler_registration."""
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
    PY_FN = "create_job_with_scheduler_registration"
    C_FN = "create_job_with_scheduler_registration"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("cron.jobs")
        stub.create_job = lambda **kw: dict(fx.get("job") or {"id": "j1", "enabled": False})
        saved_jobs = sys.modules.get("cron.jobs")
        try:
            sys.modules["cron.jobs"] = stub
            r = self._fn()
            return str(r.get("id"))
        finally:
            if saved_jobs is None:
                sys.modules.pop("cron.jobs", None)
            else:
                sys.modules["cron.jobs"] = saved_jobs

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
