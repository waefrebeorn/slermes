'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='max_message_length_for_chat'
    C_FN='cc463_max_len_for_chat_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _Sub=type('_Sub',(mod.RelayAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _self=_Sub.__new__(_Sub)
        _o1=getattr(mod.RelayAdapter,'_descriptor_for_chat',None)
        if _o1 is not None: mod.RelayAdapter._descriptor_for_chat=lambda self,cid: _types.SimpleNamespace(max_message_length=int(fx.get('max_len') or 0))
        try: return str(_self.max_message_length_for_chat('c1'))
        finally:
            if _o1 is not None: mod.RelayAdapter._descriptor_for_chat=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
