'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_delete_job'
    C_FN='cc596_handle_delete_job_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _cap={}
        _fn=mod.APIServerAdapter._handle_delete_job
        _g=_fn.__wrapped__.__globals__ if hasattr(_fn,'__wrapped__') else _fn.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('web',_types.SimpleNamespace(json_response=lambda payload,status=200: _cap.update(payload=payload,status=status) or _types.SimpleNamespace(status=status)))
        _patch('_cron_remove',lambda job_id: bool(fx.get('remove_result')))
        _patch('_notify_cron_provider_jobs_changed',lambda: None)
        _Sub=type('_Sub',(mod.APIServerAdapter,),{
            '_cron_request_guard': lambda self,request,need_job_id=False: ('job1',None),
            '_cron_error_response': lambda self,e: _types.SimpleNamespace(status=500),
            '__getattr__': lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub)
        try:
            _r=_asyncio.run(_obj._handle_delete_job(object()))
            return f"{_cap.get('status')}|{(_cap.get('payload') or {}).get('error','ok')}"
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
