"""twin for hermes_cli/auth.py:_can_open_graphical_browser (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_device_flow.py"
    PY_FN = "_can_open_graphical_browser"
    C_FN = "auth_u_can_open_graphical_browser"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
