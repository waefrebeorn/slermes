'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_IdempotencyCache.get_or_set'
    C_FN='cc701_get_or_set_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _compute(): return 'resp1'
        _self=_types.SimpleNamespace(_purge=lambda: None,_store={},_inflight={})
        _r=_asyncio.run(mod._IdempotencyCache.get_or_set(_self,'k1','fp1',_compute))
        return str(_r)+'|'+str(len(_self._store))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
