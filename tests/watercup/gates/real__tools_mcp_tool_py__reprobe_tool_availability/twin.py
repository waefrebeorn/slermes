"""twin for tools/mcp_tool.py:reprobe_tool_availability (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp_tool_agent.py"
    PY_FN = "reprobe_tool_availability"
    C_FN = "reprobe_tool_availability"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
