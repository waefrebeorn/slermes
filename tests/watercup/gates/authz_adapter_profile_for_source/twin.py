'''twin for gateway/authz_mixin.py:GatewayAuthorizationMixin._adapter_profile_for_source.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/authz_mixin.py'
    PY_FN = 'GatewayAuthorizationMixin._adapter_profile_for_source'
    C_FN = 'gz57_adapter_profile_for_source_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        import gateway.session_identity as _si
        _oio = _si.identity_of
        _fv = fx.get('identity')
        _si.identity_of = lambda s: _NS(multiplexed=bool(_fv.get('multiplexed')), transport_profile=_fv.get('transport_profile')) if isinstance(_fv, dict) else None
        obj = mod.GatewayAuthorizationMixin.__new__(mod.GatewayAuthorizationMixin)
        _ov = fx.get('owner_profile')
        obj._transport_owner = lambda s: (object(), _ov) if _ov is not None else None
        try:
            return obj._adapter_profile_for_source(_NS(profile=fx.get('source_profile')))
        finally:
            _si.identity_of = _oio

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
