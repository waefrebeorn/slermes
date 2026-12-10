'''twin for batch236:has_pending_interrupt.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'has_pending_interrupt'
    C_FN = 'cc236_has_pending_json'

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
        _obj._active_sessions = {
            _k: _types.SimpleNamespace(is_set=(lambda v=_v: bool(v)))
            for _k, _v in (fx.get('sessions') or {}).items()
        }
        return str(_obj.has_pending_interrupt(fx.get('session_key') or ''))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
