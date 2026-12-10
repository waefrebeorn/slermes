'''twin for tools/file_state.py:lock_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/file_state.py'
    PY_FN = 'lock_path'
    C_FN = 'fs48_lock_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        class _R:
            def lock_path(self, p):
                return fx.get("result") if p == fx.get("path") else "WRONG:" + p
        _g = mod.lock_path.__globals__
        _o = _g.get("_registry")
        if _o is not None:
            _g["_registry"] = _R()
        try:
            return mod.lock_path(fx.get("path") or "")
        finally:
            if _o is not None:
                _g["_registry"] = _o

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
