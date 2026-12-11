'''twin for batch399:_termux_bundled_skills_stamp_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_termux_bundled_skills_stamp_path'
    C_FN = 'cc399_stamp_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        _o1 = getattr(mod, 'get_hermes_home', None)
        if _o1 is not None:
            mod.get_hermes_home = lambda: _Path(fx.get('home') or '')
        try:
            return str(mod._termux_bundled_skills_stamp_path())
        finally:
            if _o1 is not None:
                mod.get_hermes_home = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
