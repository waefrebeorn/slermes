'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_pause_job'
    C_FN='cc594_handle_pause_job_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _lookup(self,request,fn,notify=False): return fx.get('result')
        _Sub=type('_Sub',(mod.APIServerAdapter,),{
            '_job_lookup_or_mutate': _lookup,
            '__getattr__': lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub)
        return str(_asyncio.run(_obj._handle_pause_job(object())))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
