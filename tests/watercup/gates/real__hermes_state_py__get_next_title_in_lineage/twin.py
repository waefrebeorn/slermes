'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_state.py'
    PY_FN='SessionDB.get_next_title_in_lineage'
    C_FN='cc1078_get_next_title_in_lineage_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        _store=_types.SimpleNamespace(sessions=_types.SimpleNamespace(next_title_in_lineage=lambda t: 't1 (2)'))
        _self=_types.SimpleNamespace(_store=_store,_enter=lambda: None,_exit=lambda: None,_leave=lambda: None)
        _r=mod.SessionDB.get_next_title_in_lineage(_self,'t1')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
