import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_normalize_job_record"
    C_FN = "cronjobs_normalize_job_record"

    def call(self, inp, inputs, idx=0):
        return json.dumps(self._fn(json.loads(inp)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
