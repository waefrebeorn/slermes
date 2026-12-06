"""twin for tools/mcp_tool.py:_prepend_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/common.py"
    PY_FN = "_prepend_path"
    C_FN = "_prepend_path"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
