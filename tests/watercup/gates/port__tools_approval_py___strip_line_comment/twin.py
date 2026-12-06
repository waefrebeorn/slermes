"""twin for tools/approval.py:_strip_line_comment (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/approval_smart.py"
    PY_FN = "_strip_line_comment"
    C_FN = "apr_strip_line_comment"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
