'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/credential_pool.py'
    PY_FN='PooledCredential.__post_init__'
    C_FN='cc1114_post_init_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        _o=object.__new__(mod.PooledCredential)
        _o.extra=None
        _o.provider='openrouter'
        _o.access_token='tok'
        _o.auth_type='oauth'
        mod.PooledCredential.__post_init__(_o)
        return str(_o.auth_type)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
