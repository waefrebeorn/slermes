"""twin for tools/mcp_tool.py:_watch_stdio_children (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/health.py"
    PY_FN = "_watch_stdio_children"
    C_FN = "mcp_tool_watch_stdio_children"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
