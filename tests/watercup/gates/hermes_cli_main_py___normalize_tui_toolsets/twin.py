"""twin for hermes_cli/main.py:_normalize_tui_toolsets (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_tui_launch.py"
    PY_FN = "_normalize_tui_toolsets"
    C_FN = "main_u_normalize_tui_toolsets"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
