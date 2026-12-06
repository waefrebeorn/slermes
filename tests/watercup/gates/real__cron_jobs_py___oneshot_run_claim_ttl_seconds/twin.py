import os
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_oneshot_run_claim_ttl_seconds"
    C_FN = "cronjobs_oneshot_run_claim_ttl_seconds"

    def call(self, inp, inputs, idx=0):
        if inp == "-":
            os.environ.pop("HERMES_CRON_TIMEOUT", None)
        else:
            os.environ["HERMES_CRON_TIMEOUT"] = inp
        return repr(float(self._fn()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
