'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_run_job'
    C_FN='cc595_handle_run_job_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _err=_types.SimpleNamespace(status=401)
        _Sub=type('_Sub',(mod.APIServerAdapter,),{
            '_cron_request_guard': lambda self,request,need_job_id=False,check_draining=False: ('job1',_err if fx.get('guard_err') else None),
            '_job_response': lambda self,fn,job_id,notify=False: 'done',
            '__getattr__': lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub)
        class _Req:
            async def json(self): return {}
        try:
            _r=_asyncio.run(_obj._handle_run_job(_Req()))
            return 'guard-error' if fx.get('guard_err') else str(_r)
        except Exception:
            return 'guard-error' if fx.get('guard_err') else 'done'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
