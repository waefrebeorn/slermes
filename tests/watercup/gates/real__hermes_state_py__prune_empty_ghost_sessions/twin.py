"""twin for hermes_state.py:prune_empty_ghost_sessions (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/housekeeping/maintenance.py"
    PY_FN = "prune_empty_ghost_sessions"
    C_FN = "prune_empty_ghost_sessions"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
