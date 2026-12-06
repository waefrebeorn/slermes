"""twin for cron/scheduler.py:_read_windows_pyvenv_cfg (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler_script.py"
    PY_FN = "_read_windows_pyvenv_cfg"
    C_FN = "_read_windows_pyvenv_cfg"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
