'''twin for tools/file_operations.py:_is_image.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/file_operations.py'
    PY_FN = '_is_image'
    C_FN = 'fo48_is_image_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        cls = mod.ShellFileOperations
        _g = cls._is_image.__func__.__globals__ if hasattr(cls._is_image, "__func__") else cls._is_image.__globals__
        _o = _g.get("IMAGE_EXTENSIONS")
        if _o is not None:
            _g["IMAGE_EXTENSIONS"] = set(fx.get("exts") or [])
        try:
            r = cls._is_image(fx.get("path") or "")
        except TypeError:
            r = object.__new__(cls)._is_image(fx.get("path") or "")
        finally:
            if _o is not None:
                _g["IMAGE_EXTENSIONS"] = _o
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
