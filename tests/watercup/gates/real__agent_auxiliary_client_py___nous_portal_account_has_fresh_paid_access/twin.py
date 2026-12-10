'''twin for batch181:_nous_portal_account_has_fresh_paid_access.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_nous_portal_account_has_fresh_paid_access'
    C_FN = 'cc181_nous_paid_access_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import hermes_cli.nous_account as _na
        _o1 = _na.get_nous_portal_account_info
        def _info(force_fresh=False):
            if fx.get('raises'):
                raise RuntimeError('boom')
            return _types.SimpleNamespace(paid_service_access=fx.get('paid'))
        _na.get_nous_portal_account_info = _info
        try:
            return str(mod._nous_portal_account_has_fresh_paid_access())
        finally:
            _na.get_nous_portal_account_info = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
