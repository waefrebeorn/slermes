"""twin for hermes_state.py:_db_file_was_replaced (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_holder.py"
    PY_FN = "_db_file_was_replaced"
    C_FN = "_db_file_was_replaced"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
