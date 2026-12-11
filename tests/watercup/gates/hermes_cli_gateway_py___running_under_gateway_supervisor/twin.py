'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_running_under_gateway_supervisor'
    C_FN='cc455_running_under_supervisor_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'is_gateway_supervisor_process',None)
        if _o1 is not None: mod.is_gateway_supervisor_process=lambda: bool(fx.get('result'))
        try: return str(mod._running_under_gateway_supervisor())
        finally:
            if _o1 is not None: mod.is_gateway_supervisor_process=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
