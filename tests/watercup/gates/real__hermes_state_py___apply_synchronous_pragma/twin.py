"""twin for hermes_state.py:_apply_synchronous_pragma (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "sqlite_support.py"
    PY_FN = "_apply_synchronous_pragma"
    C_FN = "_apply_synchronous_pragma"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
