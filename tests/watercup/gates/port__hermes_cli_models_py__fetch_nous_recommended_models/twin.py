'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='fetch_nous_recommended_models'
    C_FN='cc824_fetch_nous_recommended_models_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        def _raise(*a,**k):
            raise RuntimeError('x')
        _g=mod.fetch_nous_recommended_models.__globals__
        _olds={}
        for _k,_v in [('_pricing_profile_key',lambda: 'k-b824'),('_read_nous_recommended_disk',lambda b: None),('_get_json',_raise)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod.fetch_nous_recommended_models('http://127.0.0.1:9')
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
