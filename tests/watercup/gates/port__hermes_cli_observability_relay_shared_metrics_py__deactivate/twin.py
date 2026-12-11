'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='deactivate'
    C_FN='cc941_deactivate_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _th
        _self=_types.SimpleNamespace(_sessions_lock=_th.Lock(),subscriber=_types.SimpleNamespace(deactivate=lambda: None),_registered=False,_sessions={},_task_sessions_lock=_th.Lock(),_task_sessions={},_turn_sessions={},_lineage_lock=_th.Lock(),_lineages={},_lineage_of={},_release=lambda: None)
        _r=mod._Runtime.deactivate(_self)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
