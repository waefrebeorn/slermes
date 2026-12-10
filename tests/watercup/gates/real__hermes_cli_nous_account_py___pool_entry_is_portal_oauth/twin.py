'''twin for hermes_cli/nous_account.py:_pool_entry_is_portal_oauth.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/nous_account.py'
    PY_FN = '_pool_entry_is_portal_oauth'
    C_FN = 'nf66_pool_entry_oauth_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from types import SimpleNamespace as _NS
        _e = fx.get('entry') or {}
        return self._mod._pool_entry_is_portal_oauth(_NS(access_token=_e.get('access_token'), auth_type=_e.get('auth_type'), refresh_token=_e.get('refresh_token')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
