'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter.send_image'
    C_FN='cc669_send_image_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _snd(*a,**k): return _types.SimpleNamespace(success=True,error=None,link_fallback=None)
        _Fake=type('_Fake',(mod.BasePlatformAdapter,),{'send':_snd,'connect':lambda s,**k: _asyncio.sleep(0),'disconnect':lambda s: _asyncio.sleep(0),'get_chat_info':lambda s,c: _asyncio.sleep(0)})
        _self=object.__new__(_Fake)
        _r=_asyncio.run(mod.BasePlatformAdapter.send_image(_self,'chat1','http://x/i.png'))
        return str(_r.success)+'|'+str(_r.link_fallback)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
