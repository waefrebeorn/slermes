'''twin for tools/managed_tool_gateway.py:auth_json_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/managed_tool_gateway.py'
    PY_FN = 'auth_json_path'
    C_FN = 'mtg44_auth_json_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.managed_tool_gateway')
        import hermes_constants as _hc
        from pathlib import Path as _P
        _o = _hc.get_hermes_home
        _hc.get_hermes_home = lambda: _P(fx.get("home") or "")
        _omod = getattr(mod, "get_hermes_home", None)
        if _omod is not None:
            mod.get_hermes_home = _hc.get_hermes_home
        try:
            r = mod.auth_json_path()
        finally:
            _hc.get_hermes_home = _o
            if _omod is not None:
                mod.get_hermes_home = _omod
        return str(r).replace("/", chr(92))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
