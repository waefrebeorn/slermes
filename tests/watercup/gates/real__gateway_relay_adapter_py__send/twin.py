'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='send'
    C_FN='cc748_send_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _absorb(*a,**k): return None
        _self=_types.SimpleNamespace(_absorb_into_open_draft=_absorb,_transport=None)
        _r=_asyncio.run(mod.RelayAdapter.send(_self,'chat1','hi'))
        return str(_r.success)+'|'+str(_r.error)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
