"""twin for tools/process_registry.py:_handle_process (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/process_manage_tool.py"
    PY_FN = "_handle_process"
    C_FN = "_handle_process"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
