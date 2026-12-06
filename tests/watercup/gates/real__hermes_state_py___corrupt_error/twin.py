"""twin for hermes_state.py:_corrupt_error (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_holder.py"
    PY_FN = "_corrupt_error"
    C_FN = "_corrupt_error"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
