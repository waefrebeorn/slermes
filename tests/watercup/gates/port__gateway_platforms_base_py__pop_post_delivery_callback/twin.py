'''twin for batch235:pop_post_delivery_callback.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'pop_post_delivery_callback'
    C_FN = 'cc235_pop_cb_json'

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
        import json as _j
        class _CB:
            def __init__(self, marker):
                self._marker = marker
            def __call__(self, *a, **k):
                return None
        def _marker_of(cb):
            return getattr(cb, '_marker', cb if isinstance(cb, str) else str(cb))
        def _slots_render(slots):
            _out = {}
            for _k, _e in (slots or {}).items():
                if isinstance(_e, tuple) and len(_e) == 2:
                    _out[_k] = [_e[0], _marker_of(_e[1])]
                else:
                    _out[_k] = _marker_of(_e)
            return _out
        def _build_slots(spec):
            _slots = {}
            for _k, _e in (spec or {}).items():
                _cc = _e.get('cb_callable', True)
                if 'tuple' in _e:
                    _cb = _CB(_e['tuple'][1]) if _cc else _e['tuple'][1]
                    _slots[_k] = (_e['tuple'][0], _cb)
                else:
                    _slots[_k] = _CB(_e.get('bare', '')) if _cc else _e.get('bare', '')
            return _slots
        _obj._post_delivery_callbacks = _build_slots(fx.get('slots'))
        _r = _obj.pop_post_delivery_callback(fx.get('session_key') or '', generation=fx.get('generation'))
        _res = _marker_of(_r) if _r is not None else 'None'
        return f"{_res}|{_j.dumps(_slots_render(_obj._post_delivery_callbacks), sort_keys=True)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
