"""twin for hermes_cli/auth.py:_minimax_response_error_text (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_minimax.py"
    PY_FN = "_minimax_response_error_text"
    C_FN = "hermes_cli_auth_u_minimax_response_error_text"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
