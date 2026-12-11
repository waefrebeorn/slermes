'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._handle_health'
    C_FN='cc590_handle_health_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio, json as _json
        _cap={}
        _fake_web=_types.SimpleNamespace(json_response=lambda payload,status=200: _cap.update(payload=payload) or payload)
        _g=mod.APIServerAdapter._handle_health.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('web',_fake_web)
        _patch('_hermes_version',lambda: fx.get('version'))
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'__getattr__':lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub)
        try:
            _asyncio.run(_obj._handle_health(object()))
            return _json.dumps(_cap.get('payload'),sort_keys=True)
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
