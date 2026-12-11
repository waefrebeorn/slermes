'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='cached_provider_model_ids'
    C_FN='cc821_cached_provider_model_ids_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.cached_provider_model_ids.__globals__
        _old=_g.get('_normalized_cache_slug'); _g['_normalized_cache_slug']=lambda p: ''
        try:
            _r=mod.cached_provider_model_ids('')
            return str(_r)
        finally: _g['_normalized_cache_slug']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
