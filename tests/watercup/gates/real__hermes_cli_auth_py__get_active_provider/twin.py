'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='get_active_provider'
    C_FN='cc446_get_active_provider_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'_load_auth_store',None)
        if _o1 is not None: mod._load_auth_store=lambda: {'active_provider': fx.get('active')}
        try:
            _r=mod.get_active_provider(); return _r if isinstance(_r,str) else str(_r)
        finally:
            if _o1 is not None: mod._load_auth_store=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
