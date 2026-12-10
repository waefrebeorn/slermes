'''twin for tools/file_operations.py:_is_line_oriented_newline_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_is_line_oriented_newline_error"
    C_FN = "fos43_is_line_oriented_newline_error_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.file_operations_search as _fos
        return "true" if _fos._is_line_oriented_newline_error(fx.get("error")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
