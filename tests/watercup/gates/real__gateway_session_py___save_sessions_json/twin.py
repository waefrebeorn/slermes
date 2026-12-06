"""twin for gateway/session.py:_save_sessions_json (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/session_persistence.py"
    PY_FN = "_save_sessions_json"
    C_FN = "_save_sessions_json"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
