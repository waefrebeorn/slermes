"""twin for tools/mcp_tool.py:_get_mcp_stderr_log (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/config.py"
    PY_FN = "_get_mcp_stderr_log"
    C_FN = "mcp_tool_get_mcp_stderr_log"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
