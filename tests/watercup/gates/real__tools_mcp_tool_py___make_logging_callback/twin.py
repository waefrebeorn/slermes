"""twin for tools/mcp_tool.py:_make_logging_callback (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/health.py"
    PY_FN = "_make_logging_callback"
    C_FN = "_make_logging_callback"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
