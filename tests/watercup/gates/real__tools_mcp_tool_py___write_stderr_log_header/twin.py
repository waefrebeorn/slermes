"""twin for tools/mcp_tool.py:_write_stderr_log_header (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/config.py"
    PY_FN = "_write_stderr_log_header"
    C_FN = "mcp_tool_write_stderr_log_header"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
