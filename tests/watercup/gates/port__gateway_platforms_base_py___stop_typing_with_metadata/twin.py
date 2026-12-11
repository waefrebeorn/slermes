'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._stop_typing_with_metadata'
    C_FN='cc540_stop_typing_meta_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        _Sub=type('_Sub',(mod.BasePlatformAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _obj=_Sub.__new__(_Sub)
        _cap={'mode':None}
        async def _stop(chat_id,metadata=None):
            _cap['mode']='with-metadata' if metadata is not None else 'plain'
        _obj.stop_typing=_stop
        _obj._accepts_kwarg=lambda fn,name,var_kw=False,unknown=False: bool(fx.get('accepts'))
        _md={'thread_id':'t1'} if fx.get('has_metadata') else None
        _asyncio.run(_obj._stop_typing_with_metadata('chat1',_md))
        return _cap['mode']

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
