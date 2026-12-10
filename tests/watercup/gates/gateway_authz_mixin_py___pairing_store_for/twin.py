'''twin for gateway/authz_mixin.py:GatewayAuthorizationMixin._pairing_store_for.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/authz_mixin.py'
    PY_FN = 'GatewayAuthorizationMixin._pairing_store_for'
    C_FN = 'gz57_pairing_store_for_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        obj = mod.GatewayAuthorizationMixin.__new__(mod.GatewayAuthorizationMixin)
        obj.pairing_stores = dict(fx.get('pairing_stores') or {})
        obj.pairing_store = fx.get('global_store')
        return obj._pairing_store_for(_NS(profile=fx.get('source_profile')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
