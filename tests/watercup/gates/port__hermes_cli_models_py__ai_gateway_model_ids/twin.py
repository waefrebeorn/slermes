'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='ai_gateway_model_ids'
    C_FN='cc820_ai_gateway_model_ids_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.ai_gateway_model_ids.__globals__
        _old=_g.get('fetch_ai_gateway_models'); _g['fetch_ai_gateway_models']=lambda **k: []
        try:
            _r=mod.ai_gateway_model_ids()
            return str(_r)
        finally: _g['fetch_ai_gateway_models']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
