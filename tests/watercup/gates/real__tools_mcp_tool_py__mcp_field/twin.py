"""twin for tools/mcp_tool.py:mcp_field (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/common.py"
    PY_FN = "mcp_field"
    C_FN = "mcp_field"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
