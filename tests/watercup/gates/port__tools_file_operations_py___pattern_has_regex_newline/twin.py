'''twin for tools/file_operations.py:_pattern_has_regex_newline.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_pattern_has_regex_newline"
    C_FN = "fos43_pattern_has_regex_newline_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.file_operations_search as _fos
        return "true" if _fos._pattern_has_regex_newline(fx.get("pattern") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
