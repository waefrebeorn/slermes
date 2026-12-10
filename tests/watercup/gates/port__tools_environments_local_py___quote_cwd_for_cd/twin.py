'''twin for tools/environments/local.py:_quote_cwd_for_cd.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/environments/local.py'
    PY_FN = '_quote_cwd_for_cd'
    C_FN = 'lg48_quote_cwd_for_cd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        _g = mod.LocalEnvironment._quote_cwd_for_cd.__globals__
        _o = _g.get("_windows_to_msys_path")
        if _o is not None:
            _g["_windows_to_msys_path"] = lambda p: fx.get("msys") or ""
        try:
            return mod.LocalEnvironment._quote_cwd_for_cd(fx.get("cwd") or "")
        finally:
            if _o is not None:
                _g["_windows_to_msys_path"] = _o

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
