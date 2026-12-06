"""twin for gateway/run.py:combined_tool_start_callback (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_turn_progress.py"
    PY_FN = "combined_tool_start_callback"
    C_FN = "combined_tool_start_callback"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
