'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter.send_clarify'
    C_FN='cc671_send_clarify_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _cap={}
        async def _snd(**k):
            _cap.update(k); return _types.SimpleNamespace(success=True,error=None)
        _self=_types.SimpleNamespace(send=_snd)
        _asyncio.run(mod.BasePlatformAdapter.send_clarify(_self,'chat1',str(fx.get('question')),None,'cid1','sess1'))
        return _cap.get('content','')

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
