'''twin for tools/file_operations.py:_normalize_line_endings.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_normalize_line_endings"
    C_FN = "fo43_normalize_line_endings_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("tools.file_operations")
        return mod._normalize_line_endings(fx.get("text") or "", fx.get("target") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
