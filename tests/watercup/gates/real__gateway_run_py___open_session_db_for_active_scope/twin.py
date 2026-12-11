'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._open_session_db_for_active_scope'
    C_FN='cc1027_open_session_db_for_active_scope_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _cache=_types.SimpleNamespace(get=lambda key,fn,**k: fn())
        _store=_types.SimpleNamespace(_scoped_persistence=lambda: 'db1')
        _self=_types.SimpleNamespace(_session_db_handle_cache=_cache,session_store=_store)
        _r=mod.GatewayRunner._open_session_db_for_active_scope(_self)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
