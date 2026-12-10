'''twin for tools/image_source.py:_is_local_terminal_backend.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/image_source.py'
    PY_FN = '_is_local_terminal_backend'
    C_FN = 'is44_is_local_terminal_backend_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.image_source')
        import tools.environments.sandbox_scope as _ss
        import tools.terminal_scope as _ts
        _o1 = getattr(_ss, "hosted_scope", None)
        _o2 = getattr(_ts, "terminal_env", None)
        if _o1:
            _ss.hosted_scope = lambda: (object() if fx.get("hosted") else None)
        if _o2:
            _ts.terminal_env = lambda k, d=None: fx.get("env") if fx.get("env") is not None else d
        try:
            r = mod._is_local_terminal_backend()
        finally:
            if _o1:
                _ss.hosted_scope = _o1
            if _o2:
                _ts.terminal_env = _o2
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
