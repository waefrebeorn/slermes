'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_state.py'
    PY_FN='SessionDB.prune_sessions'
    C_FN='cc1041_prune_sessions_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        _store=_types.SimpleNamespace(maintenance=_types.SimpleNamespace(prune_sessions=lambda *a,**k: _types.SimpleNamespace(deleted_ids=[],count=0)),scope=_types.SimpleNamespace(profile_dir='profdir'),admissions=_types.SimpleNamespace(retired_candidates=lambda kind: []))
        _self=_types.SimpleNamespace(_store=_store,_enter=lambda: None,_exit=lambda: None,_leave=lambda: None)
        _r=mod.SessionDB.prune_sessions(_self)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
