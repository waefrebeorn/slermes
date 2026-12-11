'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_try_openrouter'
    C_FN='cc860_try_openrouter_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._try_openrouter.__globals__
        _olds={}
        for _k,_v in [('_aux_openrouter_settings',lambda: (True,'paid-model')),('_is_free_model',lambda m: False)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod._try_openrouter()
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
