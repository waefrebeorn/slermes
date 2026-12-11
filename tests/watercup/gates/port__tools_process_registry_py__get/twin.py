'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='terminal_backends/process_registry.py'
    PY_FN='ProcessRegistry.get'
    C_FN='cc902_get_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _threading
        _self=_types.SimpleNamespace(_running={},_finished={},_lock=_threading.Lock(),_resolve_prefix=lambda q: None,_refresh_detached_session=lambda s: None)
        _r=mod.ProcessRegistry.get(_self,'proc_nope')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
