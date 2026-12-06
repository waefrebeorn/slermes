"""twin for tools/approval.py:reset_current_observability_context (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/approval_context.py"
    PY_FN = "reset_current_observability_context"
    C_FN = "approval_reset_current_observability_context"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
