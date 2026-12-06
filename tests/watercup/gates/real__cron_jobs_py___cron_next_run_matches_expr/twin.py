import json
from datetime import datetime

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_cron_next_run_matches_expr"
    C_FN = "cronjobs_cron_next_run_matches_expr"

    def call(self, inp, inputs, idx=0):
        sched_s, iso = inp.rsplit("|", 1)
        dt = datetime.fromisoformat(iso.replace("Z", "+00:00"))
        return "1" if self._fn(json.loads(sched_s), dt) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
