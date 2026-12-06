"""twin for tools/mcp_tool.py:_get_lifecycle_seconds (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/common.py"
    PY_FN = "_get_lifecycle_seconds"
    C_FN = "mcp_get_lifecycle_seconds"

    def norm(self, c, result):
        c.valstr("%.17g" % float(result))


_t = _Twin()
trace = _t.trace
run = _t.run
