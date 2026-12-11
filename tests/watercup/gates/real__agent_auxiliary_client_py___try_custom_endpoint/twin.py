'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_try_custom_endpoint'
    C_FN='cc860_try_custom_endpoint_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._try_custom_endpoint.__globals__
        _old=_g.get('_resolve_custom_runtime'); _g['_resolve_custom_runtime']=lambda: ('','',None)
        try:
            _r=mod._try_custom_endpoint()
            return str(_r)
        finally: _g['_resolve_custom_runtime']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
