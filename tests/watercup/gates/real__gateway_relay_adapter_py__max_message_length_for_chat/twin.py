'''twin for batch412:max_message_length_for_chat.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'max_message_length_for_chat'
    C_FN = 'cc412_max_len_chat_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        class _Sub(mod.RelayAdapter):
            def _descriptor_for_chat(self, chat_id):
                return _types.SimpleNamespace(max_message_length=int(fx.get('max_len') or 0))
        _self = _Sub.__new__(_Sub)
        return str(_self.max_message_length_for_chat('c1'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
