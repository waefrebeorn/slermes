"""twin for gateway/run.py:_busy_start_command (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_busy.py"
    PY_FN = "_busy_start_command"
    C_FN = "_busy_start_command"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
