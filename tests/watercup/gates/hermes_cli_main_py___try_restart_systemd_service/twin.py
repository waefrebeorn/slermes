"""twin for hermes_cli/main.py:_try_restart_systemd_service (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_dashboard.py"
    PY_FN = "_try_restart_systemd_service"
    C_FN = "main_g_try_restart_systemd_service"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
