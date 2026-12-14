"""twin for hermes_cli/auth.py:_refresh_minimax_oauth_state (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_minimax.py"
    PY_FN = "_refresh_minimax_oauth_state"
    C_FN = "auth_u_refresh_minimax_oauth_state"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
