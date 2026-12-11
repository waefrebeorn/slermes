'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_set_run_status'
    C_FN='cc696_set_run_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, json as _json
        _old=getattr(mod,'_api_runs',None)
        mod._api_runs=_types.SimpleNamespace(_set_run_status=lambda s,rid,st,**k: {'status':st})
        try: return _json.dumps(mod.APIServerAdapter._set_run_status(_types.SimpleNamespace(),'run1','running'),sort_keys=True)
        finally: mod._api_runs=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
