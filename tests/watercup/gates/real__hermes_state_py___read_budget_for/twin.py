"""twin for hermes_state.py:_read_budget_for (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/readpool.py"
    PY_FN = "_read_budget_for"
    C_FN = "_read_budget_for"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
