"""twin for hermes_cli/auth.py:_sync_nous_pool_from_auth_store (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_nous.py"
    PY_FN = "_sync_nous_pool_from_auth_store"
    C_FN = "auth_u_sync_nous_pool_from_auth_store"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
