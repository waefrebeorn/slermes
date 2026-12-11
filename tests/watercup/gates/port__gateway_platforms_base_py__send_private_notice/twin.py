'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='send_private_notice'
    C_FN='cc676_send_private_notice_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _snd(**k): return _types.SimpleNamespace(success=True,error='sent')
        _self=_types.SimpleNamespace(send=_snd)
        _r=_asyncio.run(mod.BasePlatformAdapter.send_private_notice(_self,'chat1','user1','notice'))
        return str(_r.success)+'|'+str(_r.error)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
