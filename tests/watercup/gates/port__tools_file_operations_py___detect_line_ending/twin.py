'''twin for tools/file_operations.py:_detect_line_ending.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_detect_line_ending"
    C_FN = "fo43_detect_line_ending_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("tools.file_operations")
        _r = mod._detect_line_ending(fx.get("sample") or "")
        return "null" if _r is None else _r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
