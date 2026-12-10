'''twin for batch181:_resolve_nous_runtime_api.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_resolve_nous_runtime_api'
    C_FN = 'cc181_resolve_nous_runtime_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._resolve_nous_pool_runtime_api
        _o2 = mod.record_nous_credential_failure
        _o3 = mod.clear_nous_credential_failure
        _cap = {'recorded': False, 'cleared': False}
        mod._resolve_nous_pool_runtime_api = lambda force_refresh=False: (_copy.deepcopy(fx.get('pooled')) if fx.get('pooled') is not None else None)
        mod.record_nous_credential_failure = lambda exc: _cap.update(recorded=True)
        mod.clear_nous_credential_failure = lambda: _cap.update(cleared=True)
        import hermes_cli.auth as _auth
        _o4 = _auth.resolve_nous_runtime_credentials
        def _creds(timeout_seconds=15, force_refresh=False, stale_access_token=None):
            if fx.get('creds_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('creds'))
        _auth.resolve_nous_runtime_credentials = _creds
        try:
            _r = mod._resolve_nous_runtime_api()
            if _r is None:
                return f"None||{_cap['cleared']}|{_cap['recorded']}"
            return f"{_r[0]}|{_r[1]}|{_cap['cleared']}|{_cap['recorded']}"
        finally:
            mod._resolve_nous_pool_runtime_api = _o1
            mod.record_nous_credential_failure = _o2
            mod.clear_nous_credential_failure = _o3
            _auth.resolve_nous_runtime_credentials = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
