"""twin for cron/scheduler.py:_build_job_prompt (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler_prompt.py"
    PY_FN = "_build_job_prompt"
    C_FN = "_build_job_prompt"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
