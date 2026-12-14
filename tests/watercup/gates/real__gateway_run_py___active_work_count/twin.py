'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run_shutdown.py'
    PY_FN='GatewayRunner._active_work_count'
    C_FN='cc1002_active_work_count_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_running_agent_count=lambda: 0,_active_cron_job_count=lambda: 0,_active_api_run_count=lambda: 0,_active_deferred_agent_worker_count=lambda: 0)
        _r=mod.GatewayRunner._active_work_count(_self)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
