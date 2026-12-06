"""twin for hermes_state.py:collect_state_db_stats (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/dbfile.py"
    PY_FN = "collect_state_db_stats"
    C_FN = "collect_state_db_stats"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
