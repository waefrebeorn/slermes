'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='check_nous_free_tier'
    C_FN='cc816_check_nous_free_tier_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.check_nous_free_tier.__globals__
        _olds={}
        for _k,_v in [('_pricing_profile_key',lambda: 'k'),('get_cached_nous_free_tier',lambda: None)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod.check_nous_free_tier(cached_only=True)
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
