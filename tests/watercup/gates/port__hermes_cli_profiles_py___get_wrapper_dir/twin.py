'''twin for batch381:_get_wrapper_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/profiles.py'
    PY_FN = '_get_wrapper_dir'
    C_FN = 'cc381_wrapper_dir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        _orig_home = _Path.home
        _Path.home = classmethod(lambda cls: _Path(fx.get('user_home') or ''))
        try:
            return str(mod._get_wrapper_dir())
        finally:
            _Path.home = _orig_home

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
