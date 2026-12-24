"""generated twin (rebuild) for approval/detection/quoted_newlines.py:_mask_quoted_newlines"""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "approval/detection/quoted_newlines.py"
    PY_FN = "_mask_quoted_newlines"
    C_FN = "apr2_mask_quoted_newlines"
    def call(self, inp, inputs, idx=0):
        import json as _j
        try:
            v = _j.loads(inp)
        except Exception:
            v = inp
        r = self._fn(v)
        if isinstance(r, bool):
            return "true" if r else "false"
        if r is None:
            return "null"
        return str(r)
    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))
_t = _Twin()
trace = _t.trace
run = _t.run
