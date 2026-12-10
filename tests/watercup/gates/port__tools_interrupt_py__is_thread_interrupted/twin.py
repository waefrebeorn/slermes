'''twin for tools/context.py:is_thread_interrupted.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/context.py'
    PY_FN = 'is_thread_interrupted'
    C_FN = 'ctx46_is_thread_interrupted_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        _g = mod.is_thread_interrupted.__globals__
        _o = _g.get("_interrupted_threads")
        _g["_interrupted_threads"] = set(fx.get("interrupted") or [])
        try:
            r = mod.is_thread_interrupted(fx.get("thread_id"))
        finally:
            if _o is not None:
                _g["_interrupted_threads"] = _o
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
