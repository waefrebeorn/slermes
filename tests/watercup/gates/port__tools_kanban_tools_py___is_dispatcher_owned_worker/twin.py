'''twin for tools/kanban_tools.py:_is_dispatcher_owned_worker.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/kanban_tools.py'
    PY_FN = '_is_dispatcher_owned_worker'
    C_FN = 'kt46_is_dispatcher_owned_worker_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        def _dc(name, default=True):
            # the REAL _delegation_ctx wraps the registry call in try/except and
            # returns `default` on any failure; raising here would invent a divergence
            if fx.get("ctx_raises"):
                return default
            v = fx.get("ctx_value")
            return default if v is None else v
        _g = mod._is_dispatcher_owned_worker.__globals__
        _o = _g.get("_delegation_ctx")
        if _o is not None:
            _g["_delegation_ctx"] = _dc
        try:
            r = mod._is_dispatcher_owned_worker()
        finally:
            if _o is not None:
                _g["_delegation_ctx"] = _o
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
