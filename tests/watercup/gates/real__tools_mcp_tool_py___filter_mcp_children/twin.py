"""twin for tools/mcp_tool.py:_filter_mcp_children (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/lifecycle.py"
    PY_FN = "_filter_mcp_children"
    C_FN = "mcp_tool_filter_mcp_children"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
