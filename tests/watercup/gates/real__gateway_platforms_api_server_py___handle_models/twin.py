'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_models'
    C_FN='cc592_handle_models_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _cap={}
        _fn=mod.APIServerAdapter._handle_models
        _g=_fn.__wrapped__.__globals__ if hasattr(_fn,'__wrapped__') else _fn.__globals__
        _saved_g={}
        def _patch(name,val):
            _saved_g[name]=_g.get(name); _g[name]=val
        _patch('web',_types.SimpleNamespace(json_response=lambda payload,status=200: _cap.update(payload=payload) or payload))
        _o_prof=_g.get('_api_request_profile')
        _fake_prof=_types.SimpleNamespace(get=lambda: '')
        if _o_prof is not None:
            try: _g['_api_request_profile']=_fake_prof
            except Exception: pass
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'__getattr__':lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub); _obj._api_key='x'; _obj._model_name=fx.get('model'); _obj._model_routes={}
        class _Req:
            headers={'Authorization': 'Bearer x'}
        try:
            _asyncio.run(_obj._handle_models(_Req()))
            _p=_cap.get('payload') or {}
            return str((_p.get('data') or [{}])[0].get('id'))
        finally:
            for _n,_v in _saved_g.items():
                if _v is not None: _g[_n]=_v
            if _o_prof is not None:
                try: _g['_api_request_profile']=_o_prof
                except Exception: pass

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
