"""twin for cron/jobs.py:_coerce_job_text."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_coerce_job_text"
    C_FN = "cronjobs_coerce_job_text"

    def call(self, inp, inputs, idx=0):
        value_s, fb = inp.split("|", 1)
        return self._fn(json.loads(value_s), fb)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
