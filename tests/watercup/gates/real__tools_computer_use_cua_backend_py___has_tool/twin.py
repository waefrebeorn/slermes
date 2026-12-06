"""twin for tools/computer_use/cua_backend.py:_has_tool (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use/cua_backend_session.py"
    PY_FN = "_has_tool"
    C_FN = "_has_tool"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
