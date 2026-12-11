'''twin for batch394:RelayAdapter.fronts_platform.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter.fronts_platform'
    C_FN = 'cc394_fronts_platform_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, enum as _enum
        _self = mod.RelayAdapter.__new__(mod.RelayAdapter)
        _self._transport = _types.SimpleNamespace(_identities=[tuple(p) for p in (fx.get('identities') or [])])
        _plat = fx.get('platform') or ''
        if fx.get('enum_value') is not None:
            class _E(_enum.Enum):
                X = fx.get('enum_value')
            _plat = _E.X
        return str(_self.fronts_platform(_plat))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
