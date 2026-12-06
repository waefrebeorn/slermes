"""twin for cron/jobs.py:_job_running_in_this_process."""
import json
import tempfile
import uuid
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase
import cron.scheduler as _sched


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_job_running_in_this_process"
    C_FN = "cronjobs_job_running_in_this_process_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = _sched.is_job_running
        running = set(fx.get("running", []))
        try:
            _sched.is_job_running = lambda jid: jid in running
            return "1" if self._fn(fx.get("id")) else "0"
        finally:
            _sched.is_job_running = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
