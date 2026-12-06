"""twin for hermes_cli/main.py:_stop_desktop_processes_locking_build (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_desktop.py"
    PY_FN = "_stop_desktop_processes_locking_build"
    C_FN = "main_u_stop_desktop_processes_locking_build"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
