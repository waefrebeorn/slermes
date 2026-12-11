'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/memory_manager.py'
    PY_FN='MemoryManager.initialize_all'
    C_FN='cc926_initialize_all_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_providers=[],_each_provider=lambda *a,**k: None)
        _r=mod.MemoryManager.initialize_all(_self,'s1',hermes_home='C:/x')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
