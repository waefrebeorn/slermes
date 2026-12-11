'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._http_route_table'
    C_FN='cc589_http_route_table_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'__getattr__':lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub)
        _o1=getattr(mod,'_room_grants',None)
        class _FakeRG:
            def __getattr__(self,name): return lambda adapter: []
        _fake=_FakeRG()
        try:
            mod._room_grants=_fake
            _routes=_obj._http_route_table()
            return f"{len(_routes)}|{_routes[0][0]} {_routes[0][1]}|{_routes[-1][0]} {_routes[-1][1]}"
        finally:
            if _o1 is not None: mod._room_grants=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
