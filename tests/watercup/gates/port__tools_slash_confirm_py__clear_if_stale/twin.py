'''twin for tools/slash_confirm.py:clear_if_stale.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'approval/slash_confirm.py'
    PY_FN = 'clear_if_stale'
    C_FN = 'sc45_clear_if_stale_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        _g = mod.clear_if_stale.__globals__
        _op = _g.get("_pending")
        _os_ = _g.get("_is_stale")
        _g["_pending"] = {"k": {"created_at": 0}} if fx.get("present") else {}
        _g["_is_stale"] = lambda e, t: fx.get("age_seconds", 0) > t
        try:
            r = mod.clear_if_stale("k", fx.get("timeout", 0))
        finally:
            if _op is not None:
                _g["_pending"] = _op
            if _os_ is not None:
                _g["_is_stale"] = _os_
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
