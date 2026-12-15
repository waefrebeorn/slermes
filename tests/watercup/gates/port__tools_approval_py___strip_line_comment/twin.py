'''twin for tools/approval.py:_strip_line_comment.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "approval/smart.py"
    PY_FN = "_strip_line_comment"
    C_FN = "as40_strip_line_comment_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import approval.smart as _asm  # moved: tools/approval_smart.py -> approval/smart.py
        _orig = getattr(_asm, "_next_comment", None)
        if _orig is not None:
            _asm._next_comment = lambda line: fx.get("start")
        try:
            return _asm._strip_line_comment(fx.get("line") or "")
        finally:
            if _orig is not None:
                _asm._next_comment = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
