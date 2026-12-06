"""twin for hermes_state.py:_is_production_state_db (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/guard.py"
    PY_FN = "_is_production_state_db"
    C_FN = "_is_production_state_db"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
