"""twin for hermes_state.py:_apply_delete_for_wal_reset_bug (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "sqlite_support.py"
    PY_FN = "_apply_delete_for_wal_reset_bug"
    C_FN = "_apply_delete_for_wal_reset_bug"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
