"""twin for gateway/run.py:_handle_pause_command (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_busy.py"
    PY_FN = "_handle_pause_command"
    C_FN = "cmd_pause"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
