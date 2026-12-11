'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='terminal_backends/process_registry.py'
    PY_FN='_global_watch_admit'
    C_FN='cc902_global_watch_admit_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _threading
        _self=_types.SimpleNamespace(_global_watch_lock=_threading.Lock(),_global_watch_tripped_until=0.0,_global_watch_suppressed_during_trip=0,_global_watch_window_start=0.0,_global_watch_window_hits=0)
        _r=mod.ProcessRegistry._global_watch_admit(_self,1000.0)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
