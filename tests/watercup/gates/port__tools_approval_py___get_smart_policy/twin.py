"""twin for tools/approval.py:_get_smart_policy (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/approval_smart.py"
    PY_FN = "_get_smart_policy"
    C_FN = "apr2_get_smart_policy"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
