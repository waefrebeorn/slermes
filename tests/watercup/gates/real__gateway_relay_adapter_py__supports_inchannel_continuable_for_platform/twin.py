'''twin for batch412:supports_inchannel_continuable_for_platform.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'supports_inchannel_continuable_for_platform'
    C_FN = 'cc412_inchannel_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, enum as _enum
        class _Sub(mod.RelayAdapter):
            def _negotiated_descriptor(self, name):
                if fx.get('per_platform') is None:
                    return None
                return _types.SimpleNamespace(supports_inchannel_continuable=bool(fx.get('per_platform')))
        _self = _Sub.__new__(_Sub)
        _self.supports_inchannel_continuable = bool(fx.get('scalar'))
        _plat = fx.get('platform') or ''
        if fx.get('enum_value') is not None:
            class _E(_enum.Enum):
                X = fx.get('enum_value')
            _plat = _E.X
        return str(_self.supports_inchannel_continuable_for_platform(_plat))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
