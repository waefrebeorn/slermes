'''twin for tools/skill_ledger.py:_is_within.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skill_ledger.py'
    PY_FN = '_is_within'
    C_FN = 'sl45_is_within_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        _g = mod._is_within.__globals__
        _o = _g.get("_rel_posix")
        if _o is not None:
            _g["_rel_posix"] = lambda p, r: fx.get("rel")
        from pathlib import Path as _P
        try:
            r = mod._is_within(_P("root"), _P("root/x"))
        finally:
            if _o is not None:
                _g["_rel_posix"] = _o
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
