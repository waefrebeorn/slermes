"""twin for tools/mcp_oauth.py:load_oauth_metadata (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/storage.py"
    PY_FN = "load_oauth_metadata"
    C_FN = "mcpo_load_oauth_metadata"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
