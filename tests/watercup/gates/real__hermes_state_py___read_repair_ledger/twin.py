"""twin for hermes_state.py:_read_repair_ledger (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_state/repair.py"
    PY_FN = "_read_repair_ledger"
    C_FN = "_read_repair_ledger"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
