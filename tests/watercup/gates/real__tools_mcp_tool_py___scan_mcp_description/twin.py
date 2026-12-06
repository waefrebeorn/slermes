"""twin for tools/mcp_tool.py:_scan_mcp_description (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/schema.py"
    PY_FN = "_scan_mcp_description"
    C_FN = "_scan_mcp_description"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
