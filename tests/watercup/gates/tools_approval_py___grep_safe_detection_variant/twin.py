"""twin for tools/approval.py:_grep_safe_detection_variant (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/detection/grep_spans.py"
    PY_FN = "_grep_safe_detection_variant"
    C_FN = "appr_u_grep_safe_detection_variant"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
