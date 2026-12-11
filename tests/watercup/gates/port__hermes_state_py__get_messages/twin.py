'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_state.py'
    PY_FN='SessionDB.get_messages'
    C_FN='cc1040_get_messages_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        _store=_types.SimpleNamespace(messages=_types.SimpleNamespace(read_transcript=lambda sid,req: []),sessions=_types.SimpleNamespace(count_sessions=lambda q: 0))
        _self=_types.SimpleNamespace(_store=_store,_enter=lambda: None,_exit=lambda: None,_leave=lambda: None)
        _r=mod.SessionDB.get_messages(_self,'sid1')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
