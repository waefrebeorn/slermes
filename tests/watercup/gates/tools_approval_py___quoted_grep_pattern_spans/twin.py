"""twin for tools/approval.py:_quoted_grep_pattern_spans (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/detection/grep_spans.py"
    PY_FN = "_quoted_grep_pattern_spans"
    C_FN = "appr_u_quoted_grep_pattern_spans"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
