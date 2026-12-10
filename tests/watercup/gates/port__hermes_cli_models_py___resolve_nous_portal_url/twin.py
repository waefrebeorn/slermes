'''twin for batch321:_resolve_nous_portal_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = '_resolve_nous_portal_url'
    C_FN = 'cc321_resolve_portal_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, copy as _copy
        _fake = _types.ModuleType('hermes_cli.auth')
        _fake.DEFAULT_NOUS_PORTAL_URL = fx.get('default_url') or ''
        def _state(pid):
            if fx.get('raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('state'))
        _fake.get_provider_auth_state = _state
        _saved = _sys.modules.get('hermes_cli.auth')
        _sys.modules['hermes_cli.auth'] = _fake
        try:
            return mod._resolve_nous_portal_url()
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.auth', None)
            else:
                _sys.modules['hermes_cli.auth'] = _saved

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
