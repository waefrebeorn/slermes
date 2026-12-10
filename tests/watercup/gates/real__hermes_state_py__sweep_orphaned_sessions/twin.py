"""twin for hermes_state.py:sweep_orphaned_sessions (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/housekeeping/maintenance.py"
    PY_FN = "sweep_orphaned_sessions"
    C_FN = "sweep_orphaned_sessions"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
