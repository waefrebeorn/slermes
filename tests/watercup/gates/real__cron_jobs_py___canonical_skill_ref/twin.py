"""twin for cron/jobs.py:_canonical_skill_ref."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_canonical_skill_ref"
    C_FN = "cronjobs_canonical_skill_ref"

    def call(self, inp, inputs, idx=0):
        return self._fn(inp)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
