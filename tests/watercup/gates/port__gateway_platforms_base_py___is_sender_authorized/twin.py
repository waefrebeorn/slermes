'''twin for batch234:_is_sender_authorized.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_is_sender_authorized'
    C_FN = 'cc234_sender_auth_json'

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
        import copy as _copy, json as _j
        _cap = []
        def _check(user_id, chat_type, chat_id, **extra):
            _cap.append([user_id, chat_type, chat_id, dict(extra)])
            if fx.get('check_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('check_result'))
        _obj._authorization_check = _check if fx.get('has_check') else None
        _r = _obj._is_sender_authorized(fx.get('user_id'), fx.get('chat_type'), fx.get('chat_id'),
                                        is_bot=bool(fx.get('is_bot')), thread_id=fx.get('thread_id'))
        return f"{_r}|{_j.dumps(_cap, sort_keys=True)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
