'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_release_run_owner_if_forgotten'
    C_FN='cc684_release_run_owner_if_forgotten_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _old=getattr(mod,'_api_runs',None)
        _cap={}
        def _rel(s,rid): _cap['rid']=rid
        mod._api_runs=_types.SimpleNamespace(_release_run_owner_if_forgotten=_rel)
        try:
            mod.APIServerAdapter._release_run_owner_if_forgotten(_types.SimpleNamespace(),'run1')
            return 'done'
        finally: mod._api_runs=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
