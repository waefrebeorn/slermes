'''twin for batch240:set_platform_event_handler.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'set_platform_event_handler'
    C_FN = 'cc240_set_json'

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
        class _M:
            def __init__(self, marker):
                self._marker = marker
        _val = _M(fx.get('marker') or '') if fx.get('has_value') else None
        _obj.set_platform_event_handler(_val)
        _got = getattr(_obj, '_platform_event_handler', 'MISSING')
        return getattr(_got, '_marker', None) if _got is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
