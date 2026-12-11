'''twin for batch412:stream_is_message_for_chat.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'stream_is_message_for_chat'
    C_FN = 'cc412_stream_is_message_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        class _Sub(mod.RelayAdapter):
            def _descriptor_for_chat(self, chat_id):
                return _types.SimpleNamespace(platform=fx.get('platform'))
        _self = _Sub.__new__(_Sub)
        return str(_self.stream_is_message_for_chat('c1'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
