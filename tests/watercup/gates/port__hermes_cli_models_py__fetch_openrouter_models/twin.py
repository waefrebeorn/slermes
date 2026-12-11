'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='fetch_openrouter_models'
    C_FN='cc824_fetch_openrouter_models_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=getattr(mod,'_openrouter_catalog_cache',None); mod._openrouter_catalog_cache=[]
        try:
            _r=mod.fetch_openrouter_models(cache_only=True)
            return str(_r)
        finally: mod._openrouter_catalog_cache=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
