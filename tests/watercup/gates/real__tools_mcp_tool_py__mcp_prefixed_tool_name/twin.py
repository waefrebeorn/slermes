"""twin for tools/mcp_tool.py:mcp_prefixed_tool_name (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp_tool_schema.py"
    PY_FN = "mcp_prefixed_tool_name"
    C_FN = "mcp_prefixed_tool_name"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
