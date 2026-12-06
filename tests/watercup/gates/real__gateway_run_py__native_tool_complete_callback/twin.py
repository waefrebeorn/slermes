"""twin for gateway/run.py:native_tool_complete_callback (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_turn_progress.py"
    PY_FN = "native_tool_complete_callback"
    C_FN = "native_tool_complete_callback"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
