'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_clear_running_pid_cache'
    C_FN='cc554_clear_pid_cache_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _cache=getattr(mod,'_gateway_running_pid_cache',None)
        if isinstance(_cache,dict):
            for _i in range(int(fx.get('n') or 0)): _cache[('k',_i)]=(0,(),4242)
        mod._clear_running_pid_cache()
        return str(len(_cache) if isinstance(_cache,dict) else 0)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
