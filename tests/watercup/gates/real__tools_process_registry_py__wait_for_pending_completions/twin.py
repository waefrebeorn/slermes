'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='terminal_backends/process_registry.py'
    PY_FN='wait_for_pending_completions'
    C_FN='cc916_wait_for_pending_completions_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _threading
        _self=_types.SimpleNamespace(_lock=_threading.Lock(),_running={},_finished={},_reconcile_local_exit=lambda s: None)
        _r=mod.ProcessRegistry.wait_for_pending_completions(_self,timeout=0)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
