'''twin for tools/file_operations.py:_add_line_numbers.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_add_line_numbers"
    C_FN = "fo43_add_line_numbers_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import tools.tool_output_limits as _results
        import tools.file_operations as _fo
        _cls = getattr(_fo, "ShellFileOperations", None) or getattr(_fo, "FileOperations", None)
        _orig = getattr(_results, "get_max_line_length", None)
        if _orig is not None:
            _results.get_max_line_length = lambda: fx.get("max_len") or 0
        _obj = object.__new__(_cls) if _cls else _types.SimpleNamespace()
        try:
            return _obj._add_line_numbers(fx.get("content") or "", fx.get("start_line") or 1)
        finally:
            if _orig is not None:
                _results.get_max_line_length = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
