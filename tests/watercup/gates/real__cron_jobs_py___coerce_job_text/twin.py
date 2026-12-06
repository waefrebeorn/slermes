import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_coerce_job_text"
    C_FN = "cronjobs_coerce_job_text"

    def call(self, inp, inputs, idx=0):
        val_s, _, fb = inp.rpartition("|")
        return self._fn(json.loads(val_s), fb)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
