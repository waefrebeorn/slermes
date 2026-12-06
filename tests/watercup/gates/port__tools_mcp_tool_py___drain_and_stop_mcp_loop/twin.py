"""twin for tools/mcp_tool.py:_drain_and_stop_mcp_loop (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/lifecycle.py"
    PY_FN = "_drain_and_stop_mcp_loop"
    C_FN = "mct_drain_and_stop_mcp_loop"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
