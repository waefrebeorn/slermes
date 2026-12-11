'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='send_image'
    C_FN='cc746_send_image_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        class _F(mod.RelayAdapter): pass
        async def _sm(*a,**k): return None
        async def _send(*a,**k): return mod.SendResult(success=True)
        _self=object.__new__(_F); _self._send_media=_sm; _self.send=_send
        _r=_asyncio.run(mod.RelayAdapter.send_image(_self,'chat1','http://x/i.png'))
        return str(_r.success)+'|'+str(_r.error)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
