'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='curated_models_for_provider'
    C_FN='cc822_curated_models_for_provider_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.curated_models_for_provider.__globals__
        _olds={}
        for _k,_v in [('normalize_provider',lambda p: 'zzz'),('provider_model_ids',lambda p: []),('static_catalog',lambda p: [])]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod.curated_models_for_provider(None)
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
