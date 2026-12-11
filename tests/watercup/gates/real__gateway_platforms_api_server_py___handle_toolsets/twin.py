'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_toolsets'
    C_FN='cc591_handle_toolsets_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, asyncio as _asyncio
        _fake=_types.ModuleType('hermes_cli.config')
        def _load(): raise RuntimeError('boom')
        _fake.load_config=_load
        _saved=_sys.modules.get('hermes_cli.config'); _sys.modules['hermes_cli.config']=_fake
        _cap={}
        _fn=mod.APIServerAdapter._handle_toolsets.__wrapped__ if hasattr(mod.APIServerAdapter._handle_toolsets,'__wrapped__') else mod.APIServerAdapter._handle_toolsets
        _g=_fn.__globals__
        _o1=_g.get('_error_response')
        def _err(msg,status,err_type=None): _cap.update(msg=msg,status=status); return _types.SimpleNamespace(status=status)
        if _o1 is not None: _g['_error_response']=_err
        _fake_web=_types.SimpleNamespace(json_response=lambda payload,status=200: _types.SimpleNamespace(status=status,payload=payload))
        _o2=_g.get('web'); _g['web']=_fake_web
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'__getattr__':lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub); _obj._api_key=f'x'
        class _Req:
            headers={'Authorization': 'Bearer x'}
        try:
            _r=_asyncio.run(_obj._handle_toolsets(_Req()))
            return f"{_r.status}|{_cap.get('msg')}"
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.config',None)
            else: _sys.modules['hermes_cli.config']=_saved
            if _o1 is not None: _g['_error_response']=_o1
            if _o2 is not None: _g['web']=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
