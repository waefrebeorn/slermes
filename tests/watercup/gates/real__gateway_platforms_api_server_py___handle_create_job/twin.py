'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_create_job'
    C_FN='cc594_handle_create_job_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _cap={}
        _fn=mod.APIServerAdapter._handle_create_job
        _g=_fn.__wrapped__.__globals__ if hasattr(_fn,'__wrapped__') else _fn.__globals__
        _o1=_g.get('web')
        _g['web']=_types.SimpleNamespace(json_response=lambda payload,status=200: _cap.update(payload=payload,status=status) or _types.SimpleNamespace(status=status))
        _Sub=type('_Sub',(mod.APIServerAdapter,),{
            '_cron_request_guard': lambda self,request: (None,None),
            '__getattr__': lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub); _obj._MAX_NAME_LENGTH=100
        class _Req:
            async def json(self): return {'name': fx.get('name')}
        try:
            _r=_asyncio.run(_obj._handle_create_job(_Req()))
            return f"{_r.status}|{(_cap.get('payload') or {}).get('error')}"
        finally:
            if _o1 is not None: _g['web']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
