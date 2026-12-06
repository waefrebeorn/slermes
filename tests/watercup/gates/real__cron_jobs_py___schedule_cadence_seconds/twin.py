import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_schedule_cadence_seconds"
    C_FN = "cronjobs_schedule_cadence_seconds"

    def call(self, inp, inputs, idx=0):
        result = self._fn(json.loads(inp))
        return "none" if result is None else repr(float(result))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
