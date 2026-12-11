'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_update_job'
    C_FN='cc596_handle_update_job_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, asyncio as _asyncio
        _fake=_types.ModuleType('gateway.platforms.api_server_cron_jobs')
        async def _upd(adapter,request): return fx.get('result')
        _fake.handle_update_job=_upd
        _saved=_sys.modules.get('gateway.platforms.api_server_cron_jobs'); _sys.modules['gateway.platforms.api_server_cron_jobs']=_fake
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'__getattr__':lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub)
        try: return str(_asyncio.run(_obj._handle_update_job(object())))
        finally:
            if _saved is None: _sys.modules.pop('gateway.platforms.api_server_cron_jobs',None)
            else: _sys.modules['gateway.platforms.api_server_cron_jobs']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
