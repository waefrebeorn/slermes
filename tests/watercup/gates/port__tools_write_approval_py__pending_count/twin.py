'''twin for tools/write_approval.py:pending_count.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'approval/write_approval.py'
    PY_FN = 'pending_count'
    C_FN = 'wa47_pending_count_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        class _Dir:
            def exists(self):
                return bool(fx.get("exists"))
            def glob(self, pat):
                return [None] * int(fx.get("count") or 0)
        class _P:
            parent = _Dir()
        _g = mod.pending_count.__globals__
        _o = _g.get("_pending_path")
        if _o is not None:
            _g["_pending_path"] = lambda s, k: _P()
        try:
            r = mod.pending_count("skills")
        finally:
            if _o is not None:
                _g["_pending_path"] = _o
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
