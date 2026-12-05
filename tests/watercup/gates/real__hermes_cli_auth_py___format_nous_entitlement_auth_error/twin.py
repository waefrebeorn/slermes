"""twin for hermes_cli/auth.py:_format_nous_entitlement_auth_error (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_nous.py"
    PY_FN = "_format_nous_entitlement_auth_error"
    C_FN = "auth_u_format_nous_entitlement_auth_error"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
