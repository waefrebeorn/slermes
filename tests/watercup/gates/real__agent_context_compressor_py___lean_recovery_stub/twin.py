"""twin for agent/context_compressor.py:_lean_recovery_stub (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor_tail.py"
    PY_FN = "_lean_recovery_stub"
    C_FN = "_lean_recovery_stub"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
