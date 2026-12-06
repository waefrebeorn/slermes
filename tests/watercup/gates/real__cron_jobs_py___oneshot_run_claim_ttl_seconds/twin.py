"""twin for cron/jobs.py:_oneshot_run_claim_ttl_seconds."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_oneshot_run_claim_ttl_seconds"
    C_FN = "cronjobs_oneshot_run_claim_ttl_seconds"

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        saved = mod.cron_env_setting
        try:
            mod.cron_env_setting = lambda k: inp
            return "%g" % self._fn()
        finally:
            mod.cron_env_setting = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
