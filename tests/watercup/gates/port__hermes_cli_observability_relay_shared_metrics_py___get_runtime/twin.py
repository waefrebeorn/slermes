'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='_get_runtime'
    C_FN='cc939_get_runtime_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _key=mod.relay_runtime.current_profile_key()
        _old=mod._RUNTIMES.get(_key)
        mod._RUNTIMES[_key]=mod._RUNTIME_FAILED
        try:
            _r=mod._get_runtime()
            return str(_r)
        finally:
            if _old is None: mod._RUNTIMES.pop(_key,None)
            else: mod._RUNTIMES[_key]=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
