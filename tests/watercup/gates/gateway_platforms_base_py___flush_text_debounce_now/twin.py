'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='_flush_text_debounce_now'
    C_FN='cc472_flush_debounce_now_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _aio
        _Sub=type('_Sub',(mod.BasePlatformAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _self=_Sub.__new__(_Sub)
        _o1=getattr(mod.BasePlatformAdapter,'_text_debounce_store',None)
        if _o1 is not None: mod.BasePlatformAdapter._text_debounce_store=lambda self: {}
        try: return str(_aio.run(_self._flush_text_debounce_now('k1')))
        finally:
            if _o1 is not None: mod.BasePlatformAdapter._text_debounce_store=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
