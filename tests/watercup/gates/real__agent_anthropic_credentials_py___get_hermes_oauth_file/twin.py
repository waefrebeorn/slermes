'''twin for batch208:_get_hermes_oauth_file.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/anthropic_credentials.py'
    PY_FN = '_get_hermes_oauth_file'
    C_FN = 'cc208_get_oauth_file_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl
        import hermes_constants as _hc
        _o1 = _hc.get_hermes_home
        _hc.get_hermes_home = lambda: _pl.Path(fx.get('home') or '')
        _o2 = getattr(mod, 'get_hermes_home', None)
        mod.get_hermes_home = lambda: _pl.Path(fx.get('home') or '')
        try:
            return str(mod._get_hermes_oauth_file())
        finally:
            _hc.get_hermes_home = _o1
            if _o2 is not None:
                mod.get_hermes_home = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
