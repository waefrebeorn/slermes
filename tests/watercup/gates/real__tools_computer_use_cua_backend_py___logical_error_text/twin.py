"""twin for tools/computer_use/cua_backend.py:_logical_error_text (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use/cua_backend_session.py"
    PY_FN = "_logical_error_text"
    C_FN = "_logical_error_text"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
