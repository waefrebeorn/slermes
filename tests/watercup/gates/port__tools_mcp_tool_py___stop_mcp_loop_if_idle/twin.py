"""twin for tools/mcp_tool.py:_stop_mcp_loop_if_idle (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/lifecycle.py"
    PY_FN = "_stop_mcp_loop_if_idle"
    C_FN = "mct_stop_mcp_loop_if_idle"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
