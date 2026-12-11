'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='_maybe_unregister_gateway_service'
    C_FN='cc972_maybe_unregister_gateway_service_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod._s6_runtime_manager
        mod._s6_runtime_manager=lambda: None
        try:
            _r=mod._maybe_unregister_gateway_service('nope1')
            return str(_r)
        finally:
            mod._s6_runtime_manager=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
