"""twin for hermes_cli/main.py:_maybe_setup_dashboard_auth_interactively (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_dashboard.py"
    PY_FN = "_maybe_setup_dashboard_auth_interactively"
    C_FN = "main_u_maybe_setup_dashboard_auth_interactively"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
