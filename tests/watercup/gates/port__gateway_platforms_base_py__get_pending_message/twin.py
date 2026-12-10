'''twin for batch236:get_pending_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'get_pending_message'
    C_FN = 'cc236_get_pending_json'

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
        import types as _types, json as _j
        _obj._pending_messages = {
            _k: _types.SimpleNamespace(marker=_v) for _k, _v in (fx.get('pending') or {}).items()
        }
        _r = _obj.get_pending_message(fx.get('session_key') or '')
        _res = _r.marker if _r is not None else 'None'
        return f"{_res}|{_j.dumps(sorted(_obj._pending_messages.keys()))}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
