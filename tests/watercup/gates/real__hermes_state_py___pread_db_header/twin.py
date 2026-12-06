"""twin for hermes_state.py:_pread_db_header (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/dbfile.py"
    PY_FN = "_pread_db_header"
    C_FN = "_pread_db_header"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
