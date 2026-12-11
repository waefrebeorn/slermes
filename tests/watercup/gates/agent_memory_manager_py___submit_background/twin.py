'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/memory_manager.py'
    PY_FN='MemoryManager._submit_background'
    C_FN='cc929_submit_background_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _threading
        _self=_types.SimpleNamespace(_bound_scope=None,_shutting_down=True,_sync_executor=None,_sync_executor_lock=_threading.Lock())
        _r=mod.MemoryManager._submit_background(_self,lambda: None)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
