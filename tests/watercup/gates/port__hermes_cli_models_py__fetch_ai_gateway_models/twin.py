'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='fetch_ai_gateway_models'
    C_FN='cc823_fetch_ai_gateway_models_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod._ai_gateway_catalog_cache; mod._ai_gateway_catalog_cache=[]
        try:
            _r=mod.fetch_ai_gateway_models()
            return str(_r)
        finally: mod._ai_gateway_catalog_cache=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
