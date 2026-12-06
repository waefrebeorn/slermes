"""twin for cron/jobs.py:normalize_repeat_value."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "normalize_repeat_value"
    C_FN = "cronjobs_normalize_repeat_value_core"

    def call(self, inp, inputs, idx=0):
        try:
            r = self._fn(json.loads(inp))
        except Exception:
            return "raise"
        return "none" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
