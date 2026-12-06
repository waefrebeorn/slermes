"""twin for hermes_state.py:list_recent_sessions_bounded (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/sessions.py"
    PY_FN = "list_recent_sessions_bounded"
    C_FN = "list_recent_sessions_bounded"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
