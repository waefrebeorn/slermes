"""twin for cron/jobs.py:_schedule_display_for_job."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_schedule_display_for_job"
    C_FN = "cronjobs_schedule_display_for_job"

    def call(self, inp, inputs, idx=0):
        return self._fn(json.loads(inp))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
