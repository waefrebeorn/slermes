'''twin for batch149:_try_refresh_nous_paid_entitlement_credentials.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/turn_recovery.py'
    PY_FN = '_try_refresh_nous_paid_entitlement_credentials'
    C_FN = 'cc149_try_refresh_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import hermes_cli.nous_account as _na
        _o1 = _na.get_nous_portal_account_info
        def _info(force_fresh=False):
            if fx.get('account_raises'):
                raise RuntimeError('boom')
            return _types.SimpleNamespace(paid_service_access=(True if fx.get('paid_is_true') else 1))
        _na.get_nous_portal_account_info = _info
        def _refresh(force=False):
            if fx.get('refresh_raises'):
                raise RuntimeError('boom2')
            return fx.get('refresh_result')
        _agent = _types.SimpleNamespace(_try_refresh_nous_client_credentials=_refresh)
        try:
            _r = mod._try_refresh_nous_paid_entitlement_credentials(_agent)
            return str(_r)
        finally:
            _na.get_nous_portal_account_info = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
