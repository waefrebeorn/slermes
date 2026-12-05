"""twin for hermes_state.py:format_session_db_unavailable (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "storage_user_copy.py"
    PY_FN = "format_session_db_unavailable"
    C_FN = "format_session_db_unavailable"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
