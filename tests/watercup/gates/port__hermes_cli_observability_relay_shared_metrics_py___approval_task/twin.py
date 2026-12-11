'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='_approval_task'
    C_FN='cc951_approval_task_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _old=mod.relay_runtime.active_turn
        mod.relay_runtime.active_turn=lambda: None
        _self=_types.SimpleNamespace(_task_pair=lambda e: (None,None))
        try:
            _r=mod._Runtime._approval_task(_self,{})
            return str(_r)
        finally:
            mod.relay_runtime.active_turn=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
