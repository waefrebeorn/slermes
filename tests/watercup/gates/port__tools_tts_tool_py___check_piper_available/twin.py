'''twin for tools/tts_tool.py:_check_piper_available.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/tts_tool.py'
    PY_FN = '_check_piper_available'
    C_FN = 'tts46_check_piper_available_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        _g = mod._check_piper_available.__globals__
        _o = _g.get("_package_installed")
        if _o is not None:
            _g["_package_installed"] = lambda n: bool(fx.get("installed"))
        try:
            r = mod._check_piper_available()
        finally:
            if _o is not None:
                _g["_package_installed"] = _o
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
