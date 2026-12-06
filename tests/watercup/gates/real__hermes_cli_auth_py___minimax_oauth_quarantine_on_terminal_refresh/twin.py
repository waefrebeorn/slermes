"""twin for hermes_cli/auth.py:_minimax_oauth_quarantine_on_terminal_refresh (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_minimax.py"
    PY_FN = "_minimax_oauth_quarantine_on_terminal_refresh"
    C_FN = "auth_u_minimax_oauth_quarantine_on_terminal_refresh"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
