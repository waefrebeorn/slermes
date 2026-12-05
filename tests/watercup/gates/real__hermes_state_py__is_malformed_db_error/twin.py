"""twin for hermes_state.py:is_malformed_db_error (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "storage_errors.py"
    PY_FN = "is_malformed_db_error"
    C_FN = "is_malformed_db_error"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
