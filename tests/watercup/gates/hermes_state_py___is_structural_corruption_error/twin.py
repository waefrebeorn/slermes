"""twin for hermes_state.py:_is_structural_corruption_error (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_holder.py"
    PY_FN = "_is_structural_corruption_error"
    C_FN = "_is_structural_corruption_error"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
