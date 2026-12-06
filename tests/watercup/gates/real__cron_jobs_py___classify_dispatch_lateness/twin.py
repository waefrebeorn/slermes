"""twin for cron/jobs.py:_classify_dispatch_lateness."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_classify_dispatch_lateness"
    C_FN = "cronjobs_classify_dispatch_lateness_core"

    def call(self, inp, inputs, idx=0):
        lat_s, grace_s = inp.split("|", 1)
        return self._fn(float(lat_s), int(grace_s))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
