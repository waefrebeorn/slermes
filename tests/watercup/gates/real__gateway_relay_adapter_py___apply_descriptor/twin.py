'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='_apply_descriptor'
    C_FN='cc459_apply_descriptor_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _Sub=type('_Sub',(mod.RelayAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _self=_Sub.__new__(_Sub)
        _desc=_types.SimpleNamespace(max_message_length=int(fx.get('max_len') or 0),markdown_dialect=fx.get('dialect') or '',supports_inchannel_continuable=bool(fx.get('inchannel')))
        _self._apply_descriptor(_desc)
        return f"{_self.MAX_MESSAGE_LENGTH}|{_self.supports_code_blocks}|{_self.supports_inchannel_continuable}"

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
