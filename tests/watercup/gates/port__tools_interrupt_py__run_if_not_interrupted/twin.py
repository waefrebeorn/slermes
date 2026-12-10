'''twin for tools/context.py:run_if_not_interrupted.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/context.py'
    PY_FN = 'run_if_not_interrupted'
    C_FN = 'ctx46_run_if_not_interrupted_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import threading as _th
        _g = mod.run_if_not_interrupted.__globals__
        _o = _g.get("_interrupted_threads")
        _g["_interrupted_threads"] = {_th.get_ident()} if fx.get("interrupted_current") else set()
        try:
            r = mod.run_if_not_interrupted(lambda: None)
        finally:
            if _o is not None:
                _g["_interrupted_threads"] = _o
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
