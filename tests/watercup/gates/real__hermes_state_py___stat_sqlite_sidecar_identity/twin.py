"""twin for hermes_state.py:_stat_sqlite_sidecar_identity (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/dbfile.py"
    PY_FN = "_stat_sqlite_sidecar_identity"
    C_FN = "_stat_sqlite_sidecar_identity"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
