"""twin for tools/approval.py:_mask_quoted_prose (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/detection/patterns.py"
    PY_FN = "_mask_quoted_prose"
    C_FN = "_mask_quoted_prose"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
