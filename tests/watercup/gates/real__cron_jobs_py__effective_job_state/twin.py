import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "effective_job_state"
    C_FN = "cronjobs_effective_job_state"

    def call(self, inp, inputs, idx=0):
                return self._fn(json.loads(inp))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
