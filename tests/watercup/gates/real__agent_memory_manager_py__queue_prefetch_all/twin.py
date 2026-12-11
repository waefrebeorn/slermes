'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/memory_manager.py'
    PY_FN='MemoryManager.queue_prefetch_all'
    C_FN='cc925_queue_prefetch_all_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_fork_turn_hooks_suppressed=lambda: True)
        _r=mod.MemoryManager.queue_prefetch_all(_self,'q')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
