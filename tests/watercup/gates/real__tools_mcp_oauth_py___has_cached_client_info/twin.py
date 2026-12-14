"""twin for tools/mcp_oauth.py:_has_cached_client_info -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/flows.py"
    PY_FN = "_has_cached_client_info"
    C_FN = "mcpo_has_cached_client_info"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
