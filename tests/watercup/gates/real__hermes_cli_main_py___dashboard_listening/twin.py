"""twin for hermes_cli/main.py:_dashboard_listening (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_dashboard.py"
    PY_FN = "_dashboard_listening"
    C_FN = "main_u_dashboard_listening"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
