import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_compute_grace_seconds"
    C_FN = "cronjobs_compute_grace_seconds_core"

    def call(self, inp, inputs, idx=0):
        sched_s, grace_s = inp.split("|", 1)
        return str(self._fn(json.loads(sched_s), json.loads(grace_s)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
