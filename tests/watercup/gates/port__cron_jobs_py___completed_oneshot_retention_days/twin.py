import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_completed_oneshot_retention_days"
    C_FN = "completed_oneshot_retention_days_core"

    def call(self, inp, inputs, idx=0):
        saved = self._mod.load_config
        cfg = json.loads(inp)
        self._mod.load_config = lambda: cfg
        try:
            return repr(float(self._fn()))
        finally:
            self._mod.load_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
