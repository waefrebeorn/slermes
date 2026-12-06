"""twin for hermes_state.py:set_session_read (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/sessions.py"
    PY_FN = "set_session_read"
    C_FN = "set_session_read"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
