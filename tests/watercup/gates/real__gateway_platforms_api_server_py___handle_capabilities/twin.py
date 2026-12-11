'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_capabilities'
    C_FN='cc590_handle_capabilities_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _cap={}
        _fake_web=_types.SimpleNamespace(json_response=lambda payload,status=200: _cap.update(payload=payload,status=status) or payload)
        _g=mod.APIServerAdapter._handle_capabilities.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('web',_fake_web)
        _o_runs=getattr(mod,'_api_runs',None)
        mod._api_runs=_types.SimpleNamespace(_idempotency_capabilities=lambda adapter,store_type=None: {})
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'__getattr__':lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub)
        _obj._model_name=fx.get('model'); _obj._api_key=fx.get('api_key'); _obj._cors_origins=[]
        _obj.gateway_runner=None
        class _Req:
            headers={'Authorization': 'Bearer '+(fx.get('api_key') or '')}
        try:
            _asyncio.run(_obj._handle_capabilities(_Req()))
            _p=_cap.get('payload') or {}
            return f"{_p.get('model')}|{_p.get('auth',{}).get('required')}"
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v
            if _o_runs is not None: mod._api_runs=_o_runs

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
