'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway_windows.py'
    PY_FN='_gateway_pids'
    C_FN='cc493_gateway_pids_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _gw=__import__('hermes_cli.gateway',fromlist=['find_gateway_pids'])
        _o1=getattr(_gw,'find_gateway_pids',None)
        if _o1 is not None: _gw.find_gateway_pids=lambda: list(fx.get('pids') or [])
        try: return str(mod._gateway_pids())
        finally:
            if _o1 is not None: _gw.find_gateway_pids=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
