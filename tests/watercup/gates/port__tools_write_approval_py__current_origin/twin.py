'''twin for tools/write_approval.py:current_origin.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'approval/write_approval.py'
    PY_FN = 'current_origin'
    C_FN = 'wa47_current_origin_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import tools.skill_provenance as _sp
        _o = getattr(_sp, "get_current_write_origin", None)
        def _go():
            if fx.get("raises"):
                raise RuntimeError("no origin")
            return fx.get("origin") or "foreground"
        if _o is not None:
            _sp.get_current_write_origin = _go
        try:
            return mod.current_origin()
        finally:
            if _o is not None:
                _sp.get_current_write_origin = _o

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
