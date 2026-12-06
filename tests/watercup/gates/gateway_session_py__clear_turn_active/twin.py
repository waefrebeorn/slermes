"""twin for gateway/session.py:clear_turn_active (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/session_lifecycle.py"
    PY_FN = "clear_turn_active"
    C_FN = "session_clear_turn_active"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
