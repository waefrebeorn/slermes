'''twin for tools/file_operations.py:_is_likely_binary.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/file_operations.py'
    PY_FN = '_is_likely_binary'
    C_FN = 'fo48_is_likely_binary_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        cls = mod.ShellFileOperations
        _f = cls._is_likely_binary
        _g = _f.__func__.__globals__ if hasattr(_f, "__func__") else _f.__globals__
        _o = _g.get("has_binary_extension")
        if _o is not None:
            _g["has_binary_extension"] = lambda p: bool(fx.get("has_binary_ext"))
        r = object.__new__(cls)._is_likely_binary(fx.get("path") or "", fx.get("sample"))
        if _o is not None:
            _g["has_binary_extension"] = _o
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
