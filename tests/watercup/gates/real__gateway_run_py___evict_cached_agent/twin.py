'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._evict_cached_agent'
    C_FN='cc1010_evict_cached_agent_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _th
        _self=_types.SimpleNamespace(_agent_cache={},_agent_cache_lock=_th.Lock(),_peek_session_state=lambda k: None)
        _r=mod.GatewayRunner._evict_cached_agent(_self,'sk1')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
