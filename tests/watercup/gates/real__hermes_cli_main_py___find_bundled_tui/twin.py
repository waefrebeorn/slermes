"""twin for hermes_cli/main.py:_find_bundled_tui (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_tui_launch.py"
    PY_FN = "_find_bundled_tui"
    C_FN = "main_u_find_bundled_tui"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
