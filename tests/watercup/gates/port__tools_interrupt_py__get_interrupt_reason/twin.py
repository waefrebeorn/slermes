'''twin for tools/context.py:get_interrupt_reason.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/context.py'
    PY_FN = 'get_interrupt_reason'
    C_FN = 'ctx46_get_interrupt_reason_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import threading as _th
        _g = mod.get_interrupt_reason.__globals__
        _o = _g.get("_interrupt_reasons")
        _g["_interrupt_reasons"] = {_th.get_ident(): fx.get("reason")} if fx.get("reason") is not None else {}
        try:
            r = mod.get_interrupt_reason()
        finally:
            if _o is not None:
                _g["_interrupt_reasons"] = _o
        return r if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
