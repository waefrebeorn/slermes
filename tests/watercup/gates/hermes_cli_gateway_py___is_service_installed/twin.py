'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_is_service_installed'
    C_FN='cc467_is_service_installed_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'_installed_service_kind',None)
        if _o1 is not None: mod._installed_service_kind=lambda: fx.get('kind')
        try: return str(mod._is_service_installed())
        finally:
            if _o1 is not None: mod._installed_service_kind=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
