"""twin for gateway/run.py:_active_cron_job_count (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_shutdown.py"
    PY_FN = "_active_cron_job_count"
    C_FN = "_active_cron_job_count"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
