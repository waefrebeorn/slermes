'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._close_cached_session_dbs'
    C_FN='cc589_close_cached_dbs_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _cap={'closed':False}
        _fake=_types.ModuleType('gateway.platforms.api_server_store')
        _fake.close_cached_stores=lambda adapter: _cap.update(closed=True)
        _saved=_sys.modules.get('gateway.platforms.api_server_store'); _sys.modules['gateway.platforms.api_server_store']=_fake
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'__getattr__':lambda self,name: (lambda *a,**kw: None)})
        _obj=_Sub.__new__(_Sub)
        try:
            _obj._close_cached_session_dbs()
            return 'done'
        finally:
            if _saved is None: _sys.modules.pop('gateway.platforms.api_server_store',None)
            else: _sys.modules['gateway.platforms.api_server_store']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
