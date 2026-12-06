"""twin for tools/mcp_tool.py:_npx_cached_bin (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/config.py"
    PY_FN = "_npx_cached_bin"
    C_FN = "_npx_cached_bin"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
