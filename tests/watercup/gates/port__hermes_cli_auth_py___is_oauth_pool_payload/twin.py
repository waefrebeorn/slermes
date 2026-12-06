"""twin for hermes_cli/auth.py:_is_oauth_pool_payload (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_oauth_grants.py"
    PY_FN = "_is_oauth_pool_payload"
    C_FN = "_is_oauth_pool_payload"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
