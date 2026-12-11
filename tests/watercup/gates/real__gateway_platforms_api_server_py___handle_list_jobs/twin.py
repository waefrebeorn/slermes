'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_list_jobs'
    C_FN='cc593_handle_list_jobs_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _cap={}
        _fn=mod.APIServerAdapter._handle_list_jobs
        _g=_fn.__wrapped__.__globals__ if hasattr(_fn,'__wrapped__') else _fn.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('web',_types.SimpleNamespace(json_response=lambda payload,status=200: _cap.update(payload=payload) or payload))
        _patch('_cron_list',lambda include_disabled=False: ['j1']*int(fx.get('jobs_n') or 0))
        _err=_types.SimpleNamespace(status=401)
        async def _lookup(request,fn,notify=False): return 'sentinel'
        _Sub=type('_Sub',(mod.APIServerAdapter,),{
            '_cron_request_guard': lambda self,request: (None,_err if fx.get('guard_err') else None),
            '_cron_error_response': lambda self,e: _types.SimpleNamespace(status=500),
            '_job_lookup_or_mutate': _lookup,
            '__getattr__': lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub)
        class _Req:
            query={}
        try:
            _r=_asyncio.run(_obj._handle_list_jobs(_Req()))
            if fx.get('guard_err'): return 'guard-error'
            return f"jobs:{len((_cap.get('payload') or {}).get('jobs',[]))}"
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
