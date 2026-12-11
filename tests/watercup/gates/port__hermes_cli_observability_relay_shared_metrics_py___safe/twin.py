'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='_safe'
    C_FN='cc938_safe_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod._Runtime.__dict__.get('_guarded')
        mod._Runtime._guarded=classmethod(lambda cls,msg,cb,*a,**k: 'guarded')
        try:
            _r=mod._Runtime._safe(lambda: 1)
            return str(_r)
        finally:
            if _old is not None: mod._Runtime._guarded=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
