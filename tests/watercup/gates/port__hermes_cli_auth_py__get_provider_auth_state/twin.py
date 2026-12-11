'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='get_provider_auth_state'
    C_FN='cc446_get_provider_state_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import json as _j
        _o1=getattr(mod,'_load_auth_store',None)
        if _o1 is not None: mod._load_auth_store=lambda: {}
        _o2=getattr(mod,'_load_provider_state',None)
        if _o2 is not None: mod._load_provider_state=lambda store,pid: fx.get('state')
        try: return _j.dumps(mod.get_provider_auth_state('nous'),sort_keys=True)
        finally:
            if _o1 is not None: mod._load_auth_store=_o1
            if _o2 is not None: mod._load_provider_state=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
