'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='interrupt_active_runs'
    C_FN='cc700_interrupt_active_runs_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _old=getattr(mod,'_api_runs',None)
        mod._api_runs=_types.SimpleNamespace(_mark_shutdown_interrupted_runs=lambda s,ids: None)
        _self=_types.SimpleNamespace(_active_run_tasks={},_active_run_agents={},_shutdown_interruptible_agents={})
        try: return str(mod.APIServerAdapter.interrupt_active_runs(_self,'shutdown'))
        finally: mod._api_runs=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
