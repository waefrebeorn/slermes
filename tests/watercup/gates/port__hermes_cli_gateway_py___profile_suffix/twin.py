'''twin for hermes_cli/gateway.py:_profile_suffix.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_profile_suffix'
    C_FN = 'gw75_profile_suffix_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.gateway as _gw
        import hermes_constants as _hc
        from pathlib import Path as _P
        _oh, _od, _oob = _gw.get_hermes_home, _hc.get_default_hermes_root, _gw._home_owns_bare_service_name
        _gw.get_hermes_home = lambda: _P(fx.get('home') or '')
        _hc.get_default_hermes_root = lambda: _P(fx.get('default_seam') or '')
        _gw._home_owns_bare_service_name = lambda home: bool(fx.get('owns_bare'))
        try:
            return mod._profile_suffix()
        finally:
            _gw.get_hermes_home = _oh
            _hc.get_default_hermes_root = _od
            _gw._home_owns_bare_service_name = _oob

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
