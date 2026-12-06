"""twin for tools/computer_use/cua_backend.py:_resolve_mcp_invocation (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use/cua_backend_driver.py"
    PY_FN = "_resolve_mcp_invocation"
    C_FN = "cua_u_resolve_mcp_invocation"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
