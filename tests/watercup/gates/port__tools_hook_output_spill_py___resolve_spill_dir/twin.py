'''twin for tools/hook_output_spill.py:_resolve_spill_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/hook_output_spill.py'
    PY_FN = '_resolve_spill_dir'
    C_FN = 'hos44_resolve_spill_dir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.hook_output_spill')
        import hermes_constants as _hc
        from pathlib import Path as _P
        _o1 = _hc.get_hermes_home
        _o2 = _os.path.expanduser
        _hc.get_hermes_home = lambda: _P(fx.get("home") or "")
        _os.path.expanduser = lambda p: fx.get("expand_home") or p
        try:
            r = mod._resolve_spill_dir(fx.get("directory_override"), fx.get("session_id"))
        finally:
            _hc.get_hermes_home = _o1
            _os.path.expanduser = _o2
        return str(r).replace("/", chr(92))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
