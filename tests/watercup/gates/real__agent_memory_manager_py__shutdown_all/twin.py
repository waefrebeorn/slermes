'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/memory_manager.py'
    PY_FN='shutdown_all'
    C_FN='cc932_shutdown_all_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_drain_sync_executor=lambda: None,_each_provider=lambda *a,**k: None,_providers=[])
        _r=mod.MemoryManager.shutdown_all(_self)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
