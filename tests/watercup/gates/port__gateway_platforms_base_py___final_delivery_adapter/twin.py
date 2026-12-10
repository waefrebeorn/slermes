'''twin for batch234:_final_delivery_adapter.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_final_delivery_adapter'
    C_FN = 'cc234_final_adapter_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _Sub = type('Sub', (mod.BasePlatformAdapter,), {
            'connect': lambda self: None,
            'disconnect': lambda self: None,
            'get_chat_info': lambda self, *a, **k: None,
            'send': lambda self, *a, **k: None,
        })
        _obj = _Sub.__new__(_Sub)
        import types as _types
        _obj.platform = _types.SimpleNamespace(value=fx.get('platform') or '')
        _live = _Sub.__new__(_Sub)
        _live.platform = _types.SimpleNamespace(value=fx.get('live_platform') or '')
        _live._marker = fx.get('live_marker')
        def _mk_resolve():
            _k = fx.get('resolve_kind') or 'missing'
            if _k == 'raises':
                def _r(source):
                    raise RuntimeError('boom')
                return _r
            if _k == 'value':
                return lambda source: _live if fx.get('live_is_adapter') else 'not-an-adapter'
            return None
        _obj.gateway_runner = _types.SimpleNamespace(_delivery_adapter_for=_mk_resolve())
        _r = _obj._final_delivery_adapter(None)
        return 'self' if _r is _obj else str(getattr(_r, '_marker', _r))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
