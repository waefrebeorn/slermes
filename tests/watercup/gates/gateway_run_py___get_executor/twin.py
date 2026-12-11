'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._get_executor'
    C_FN='cc988_get_executor_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _old=mod.GatewayRunner.__dict__.get('_get_or_create_pool')
        mod.GatewayRunner._get_or_create_pool=classmethod(lambda cls,s,a,f: 'exec1')
        _self=_types.SimpleNamespace()
        try:
            _r=mod.GatewayRunner._get_executor(_self)
            return str(_r)
        finally:
            if _old is not None: mod.GatewayRunner._get_or_create_pool=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
