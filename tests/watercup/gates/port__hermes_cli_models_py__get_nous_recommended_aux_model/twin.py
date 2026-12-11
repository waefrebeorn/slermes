'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='get_nous_recommended_aux_model'
    C_FN='cc825_get_nous_recommended_aux_model_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.get_nous_recommended_aux_model.__globals__
        _olds={}
        for _k,_v in [('_resolve_nous_portal_url',lambda: 'http://x'),('fetch_nous_recommended_models',lambda *a,**k: {})]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod.get_nous_recommended_aux_model()
            return 'None' if _r is None else str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
