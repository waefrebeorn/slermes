'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_state.py'
    PY_FN='SessionDB.resolve_session_by_title'
    C_FN='cc1078_resolve_session_by_title_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        _store=_types.SimpleNamespace(sessions=_types.SimpleNamespace(resolve_by_title=lambda t: 'sid1'))
        _self=_types.SimpleNamespace(_store=_store,_enter=lambda: None,_exit=lambda: None,_leave=lambda: None)
        _r=mod.SessionDB.resolve_session_by_title(_self,'t1')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
