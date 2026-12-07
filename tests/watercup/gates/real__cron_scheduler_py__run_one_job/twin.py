"""twin for cron/scheduler.py:run_one_job."""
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
    PY_FN = "run_one_job"
    C_FN = "run_one_job"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_reg = getattr(mod, "_try_register_running_job", None)
        saved_body = getattr(mod, "_run_one_job_body", None)
        try:
            if saved_reg is not None:
                mod._try_register_running_job = lambda job: True
            if saved_body is not None:
                mod._run_one_job_body = lambda job, **kw: "body-sentinel"
            r = self._fn(fx.get("job") or {"id": "j1"})
            return str(r)
        finally:
            if saved_reg is not None:
                mod._try_register_running_job = saved_reg
            if saved_body is not None:
                mod._run_one_job_body = saved_body

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
