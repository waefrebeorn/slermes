'''twin for batch240:set_topic_recovery_fn.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'set_topic_recovery_fn'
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
        _obj.set_topic_recovery_fn(_val)
        _got = getattr(_obj, '_topic_recovery_fn', 'MISSING')
        return getattr(_got, '_marker', None) if _got is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
