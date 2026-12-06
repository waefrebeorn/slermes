"""twin for cron/scheduler.py:_windows_cron_python_invocation (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler_script.py"
    PY_FN = "_windows_cron_python_invocation"
    C_FN = "cron_scheduler_u_windows_cron_python_invocation"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
