'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='message_len_fn_for_chat'
    C_FN='cc726_message_len_fn_for_chat_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_descriptor_for_chat=lambda cid: _types.SimpleNamespace(len_unit=str(fx.get('unit'))))
        return str(mod.RelayAdapter.message_len_fn_for_chat(_self,'chat1').__name__)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
