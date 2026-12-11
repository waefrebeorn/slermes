'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_try_payment_fallback'
    C_FN='cc863_try_payment_fallback_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._try_payment_fallback.__globals__
        _olds={}
        for _k,_v in [('_normalize_main_runtime',lambda mr: {'provider':'zzz'}),('_read_main_provider',lambda: 'zzz'),('_discovery_chain_allowed',lambda *a,**k: False)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod._try_payment_fallback('yyy')
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
