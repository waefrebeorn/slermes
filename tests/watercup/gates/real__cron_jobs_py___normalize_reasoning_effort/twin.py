import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_normalize_reasoning_effort"
    C_FN = "cronjobs_normalize_reasoning_effort"

    def call(self, inp, inputs, idx=0):
        value = json.loads(inp)
        try:
            result = self._fn(value)
        except ValueError:
            return "raise"
        return result if result is not None else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
