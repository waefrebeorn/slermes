"""twin for cron/jobs.py:_classify_stale_cron_next_run."""
import json
from datetime import datetime

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_classify_stale_cron_next_run"
    C_FN = "cronjobs_classify_stale_cron_next_run_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return self._fn(fx.get("schedule"), datetime.fromisoformat(fx.get("raw")), datetime.fromisoformat(fx.get("next")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
