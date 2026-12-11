'''twin b442'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='get_service_name'
    C_FN='cc442_service_name_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'_profile_suffix',None)
        if _o1 is not None: mod._profile_suffix=lambda: fx.get('suffix') or ''
        _o2=getattr(mod,'_SERVICE_BASE',None); mod._SERVICE_BASE=fx.get('base') or ''
        try: return mod.get_service_name()
        finally:
            if _o1 is not None: mod._profile_suffix=_o1
            if _o2 is not None: mod._SERVICE_BASE=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
