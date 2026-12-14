"""twin for tools/mcp_oauth.py:_ensure_sdk_loaded (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/flows.py"
    PY_FN = "_ensure_sdk_loaded"
    C_FN = "mcpo_ensure_sdk_loaded"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
