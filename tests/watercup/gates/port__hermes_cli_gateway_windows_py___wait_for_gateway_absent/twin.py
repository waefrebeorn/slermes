'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway_windows.py'
    PY_FN='_wait_for_gateway_absent'
    C_FN='cc483_wait_absent_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'poll_until',None)
        if _o1 is not None: mod.poll_until=lambda fn,timeout,interval: bool(fx.get('poll_result'))
        try: return str(mod._wait_for_gateway_absent(0.1,0.1))
        finally:
            if _o1 is not None: mod.poll_until=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
