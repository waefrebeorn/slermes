'''twin for batch239:max_message_length_for_chat.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'max_message_length_for_chat'
    C_FN = 'cc239_max_len_json'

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
        import copy as _copy
        if fx.get('has_attr'):
            _obj.MAX_MESSAGE_LENGTH = _copy.deepcopy(fx.get('max_len'))
        else:
            try:
                del _obj.MAX_MESSAGE_LENGTH
            except Exception:
                pass
        return str(_obj.max_message_length_for_chat('c1'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
