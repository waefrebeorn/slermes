'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_retry_same_provider_async'
    C_FN='cc872_retry_same_provider_async_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        async def _relay(*a,**k):
            return 'resp1'
        async def _aoutcome(coro):
            return (await coro,None)
        _g=mod._retry_same_provider_async.__globals__
        _olds={}
        for _k,_v in [('_prepare_same_provider_retry',lambda **k: (object(),{'model':'m1'})),('_relay_async_completion',_relay),('_validate_llm_response',lambda r,task=None: r),('_aoutcome',_aoutcome)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=_asyncio.run(mod._retry_same_provider_async(resolved_provider='zzz',resolved_api_mode=None,task='task1'))
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
