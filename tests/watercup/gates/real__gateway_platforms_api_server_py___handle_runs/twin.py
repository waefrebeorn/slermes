'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_runs'
    C_FN='cc597_handle_runs_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _fake=_types.SimpleNamespace(_uses_room_run_auth=lambda *a,**kw: False)
        async def _runs(adapter,request,_api_server=None): return fx.get('result')
        _fake._handle_runs=_runs
        _o1=getattr(mod,'_api_runs',None); mod._api_runs=_fake
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'__getattr__':lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub); _obj._api_key='x'; _obj._pending_agent_requests=0
        try: return str(_asyncio.run(_obj._handle_runs(_types.SimpleNamespace(headers={'Authorization':'Bearer x'}))))
        finally:
            if _o1 is not None: mod._api_runs=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
