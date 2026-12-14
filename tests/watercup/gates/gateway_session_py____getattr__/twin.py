"""twin for gateway/session.py:__getattr__ -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/session.py"
    PY_FN = "__getattr__"
    C_FN = "session_dunder_getattr"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
