"""twin for hermes_state.py:_bump_schema_cookie (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/repair.py"
    PY_FN = "_bump_schema_cookie"
    C_FN = "_bump_schema_cookie"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
