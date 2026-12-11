'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='RelayAdapter.stream_is_message_for_chat'
    C_FN='cc526_stream_is_message_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _obj=mod.RelayAdapter.__new__(mod.RelayAdapter)
        _o1=getattr(mod.RelayAdapter,'_descriptor_for_chat',None)
        if _o1 is not None: mod.RelayAdapter._descriptor_for_chat=lambda self,cid: _types.SimpleNamespace(platform=fx.get('platform'))
        try: return str(_obj.stream_is_message_for_chat('chat1'))
        finally:
            if _o1 is not None: mod.RelayAdapter._descriptor_for_chat=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
