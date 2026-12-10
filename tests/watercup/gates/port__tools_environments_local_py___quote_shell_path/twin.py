'''twin for tools/environments/local.py:_quote_shell_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/environments/local.py'
    PY_FN = '_quote_shell_path'
    C_FN = 'lg48_quote_shell_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        _cls = mod.LocalEnvironment
        _g = _cls._quote_shell_path.__globals__
        _o = _g.get("_quote_bash_path")
        if _o is not None:
            _g["_quote_bash_path"] = lambda p: fx.get("quoted")
        try:
            return object.__new__(_cls)._quote_shell_path(fx.get("path") or "")
        finally:
            if _o is not None:
                _g["_quote_bash_path"] = _o

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
