'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run_shutdown.py'
    PY_FN='GatewayRunner._track_deferred_agent_worker'
    C_FN='cc1001_track_deferred_agent_worker_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        class _Fut:
            def add_done_callback(self,cb): return None
        _fut=_Fut()
        _self=_types.SimpleNamespace(_deferred_agent_workers={})
        _r=mod.GatewayRunner._track_deferred_agent_worker(_self,_fut,object())
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
