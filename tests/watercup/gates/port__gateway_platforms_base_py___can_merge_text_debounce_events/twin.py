'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='_can_merge_text_debounce_events'
    C_FN='cc536_can_merge_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        class _Ev:
            def __init__(self,fx): self._fx=fx
            def same_burst_sender(self,other): return bool(self._fx.get('same_sender'))
            def reply_context_conflicts(self,other): return bool(self._fx.get('conflicts'))
        _Sub=type('_Sub',(mod.BasePlatformAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None}); _obj=_Sub.__new__(_Sub)
        return str(_obj._can_merge_text_debounce_events(_Ev(fx),_Ev(fx)))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
