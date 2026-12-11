'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_refresh_nous_auxiliary_client'
    C_FN='cc866_refresh_nous_auxiliary_client_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._refresh_nous_auxiliary_client.__globals__
        _old=_g.get('_resolve_nous_runtime_api'); _g['_resolve_nous_runtime_api']=lambda **k: None
        try:
            _r=mod._refresh_nous_auxiliary_client(cache_provider='nous',model='m1',async_mode=False)
            return str(_r)
        finally: _g['_resolve_nous_runtime_api']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
