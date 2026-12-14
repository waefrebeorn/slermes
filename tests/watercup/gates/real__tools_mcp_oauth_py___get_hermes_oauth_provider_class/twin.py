"""twin for tools/mcp_oauth.py:_get_hermes_oauth_provider_class (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/flows.py"
    PY_FN = "_get_hermes_oauth_provider_class"
    C_FN = "_get_hermes_oauth_provider_class"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
