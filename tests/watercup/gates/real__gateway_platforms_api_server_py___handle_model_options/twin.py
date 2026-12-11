'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_model_options'
    C_FN='cc592_handle_model_options_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, asyncio as _asyncio
        _fake=_types.ModuleType('hermes_cli.inventory')
        def _build(*a,**kw): raise RuntimeError('boom')
        _fake.build_model_options_payload=_build; _fake.load_picker_context=lambda: {}
        _saved=_sys.modules.get('hermes_cli.inventory'); _sys.modules['hermes_cli.inventory']=_fake
        _cap={}
        _fn=mod.APIServerAdapter._handle_model_options
        _g=_fn.__wrapped__.__globals__ if hasattr(_fn,'__wrapped__') else _fn.__globals__
        _saved_g={}
        def _patch(name,val):
            _saved_g[name]=_g.get(name); _g[name]=val
        def _err(msg,status,code=None,err_type=None): _cap.update(msg=msg,status=status); return _types.SimpleNamespace(status=status)
        _patch('_error_response',_err)
        _patch('web',_types.SimpleNamespace(json_response=lambda payload,status=200: _types.SimpleNamespace(status=status,payload=payload)))
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'__getattr__':lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub); _obj._api_key='x'
        class _Req:
            headers={'Authorization': 'Bearer x'}
            query={}
        try:
            _r=_asyncio.run(_obj._handle_model_options(_Req()))
            return f"{_r.status}|{_cap.get('msg')}"
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.inventory',None)
            else: _sys.modules['hermes_cli.inventory']=_saved
            for _n,_v in _saved_g.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
