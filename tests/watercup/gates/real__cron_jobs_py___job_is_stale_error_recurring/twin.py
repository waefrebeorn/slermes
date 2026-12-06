"""twin for cron/jobs.py:_job_is_stale_error_recurring."""
import json
from datetime import datetime, timezone

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_job_is_stale_error_recurring"
    C_FN = "cronjobs_job_is_stale_error_recurring"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        job = fx["job"]
        now = datetime.fromtimestamp(fx["now"], tz=timezone.utc)
        return "1" if self._fn(job, job.get("schedule"), now) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
