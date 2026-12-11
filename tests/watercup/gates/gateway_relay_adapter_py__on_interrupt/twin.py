'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='RelayAdapter.on_interrupt'
    C_FN='cc528_on_interrupt_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        _obj=mod.RelayAdapter.__new__(mod.RelayAdapter)
        _cap={'called':False}
        async def _isa(session_key,chat_id): _cap['called']=True
        _obj.interrupt_session_activity=_isa
        _asyncio.run(_obj.on_interrupt('sk','chat1'))
        return str(_cap['called'])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
