import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_is_recoverable_error_job"
    C_FN = "_is_recoverable_error_job"

    def call(self, inp, inputs, idx=0):
                return "1" if self._fn(json.loads(inp)) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
