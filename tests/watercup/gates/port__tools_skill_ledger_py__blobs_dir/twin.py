'''twin for tools/skill_ledger.py:blobs_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skill_ledger.py'
    PY_FN = 'blobs_dir'
    C_FN = 'sl45_blobs_dir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.skill_ledger')
        import hermes_constants as _hc
        from pathlib import Path as _P
        _o1 = _hc.get_hermes_home
        _hc.get_hermes_home = lambda: _P(fx.get("home") or "")
        _om = getattr(mod, "get_hermes_home", None)
        if _om is not None:
            mod.get_hermes_home = _hc.get_hermes_home
        try:
            r = mod.blobs_dir()
        finally:
            _hc.get_hermes_home = _o1
            if _om is not None:
                mod.get_hermes_home = _om
        return str(r).replace("/", chr(92))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
