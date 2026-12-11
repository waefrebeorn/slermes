'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_cron_fire'
    C_FN='cc597_handle_cron_fire_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, asyncio as _asyncio
        _fake=_types.ModuleType('plugins.cron_providers.chronos.verify')
        _fake.fire_verification_settings=lambda: {}
        _fake.get_fire_verifier=lambda: object()
        _saved=_sys.modules.get('plugins.cron_providers.chronos.verify'); _sys.modules['plugins.cron_providers.chronos.verify']=_fake
        _cap={}
        _fn=mod.APIServerAdapter._handle_cron_fire
        _g=_fn.__wrapped__.__globals__ if hasattr(_fn,'__wrapped__') else _fn.__globals__
        _saved_g={}
        def _patch(name,val):
            _saved_g[name]=_g.get(name); _g[name]=val
        async def _raise_verifier(verifier,**kw): raise RuntimeError('boom')
        _patch('_call_verifier',_raise_verifier)
        _patch('web',_types.SimpleNamespace(json_response=lambda payload,status=200: _cap.update(payload=payload,status=status) or _types.SimpleNamespace(status=status)))
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'__getattr__':lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub)
        class _Req:
            headers={'Authorization': 'Bearer tok1'}; method='POST'; path_qs='/api/cron/fire'; path='/api/cron/fire'
        try:
            _r=_asyncio.run(_obj._handle_cron_fire(_Req()))
            return f"{_cap.get('status')}|{(_cap.get('payload') or {}).get('error')}"
        finally:
            if _saved is None: _sys.modules.pop('plugins.cron_providers.chronos.verify',None)
            else: _sys.modules['plugins.cron_providers.chronos.verify']=_saved
            for _n,_v in _saved_g.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
