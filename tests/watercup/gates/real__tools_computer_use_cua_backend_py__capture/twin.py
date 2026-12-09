"""twin for tools/computer_use/cua_backend.py:capture (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/session_command_sink.py"
    PY_FN = "capture"
    C_FN = "capture"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
