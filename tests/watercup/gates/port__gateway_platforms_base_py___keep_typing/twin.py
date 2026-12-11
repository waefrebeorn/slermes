'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._keep_typing'
    C_FN='cc539_keep_typing_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        _Sub=type('_Sub',(mod.BasePlatformAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _obj=_Sub.__new__(_Sub)
        _obj._typing_paused=set()
        _cap={'n':0}
        async def _st(chat_id,metadata=None): _cap['n']+=1
        _obj.send_typing=_st
        _ev=_asyncio.Event()
        if fx.get('stop_set'): _ev.set()
        _asyncio.run(_obj._keep_typing('chat1',stop_event=_ev))
        return str(_cap['n'])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
