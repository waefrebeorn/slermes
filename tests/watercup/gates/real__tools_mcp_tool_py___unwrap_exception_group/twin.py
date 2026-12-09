"""twin for tools/mcp_tool.py:_unwrap_exception_group (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/errors.py"
    PY_FN = "_unwrap_exception_group"
    C_FN = "mcp_unwrap_exception_group"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
