'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='_fetch_ai_gateway_models'
    C_FN='cc816_fetch_ai_gateway_models_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._fetch_ai_gateway_models.__globals__
        _old=_g.get('_provider_env'); _g['_provider_env']=lambda name: ''
        try:
            _r=mod._fetch_ai_gateway_models()
            return 'None' if _r is None else str(_r)
        finally: _g['_provider_env']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
