'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway_windows.py'
    PY_FN='_windows_stop_drain_timeout'
    C_FN='cc453_stop_drain_timeout_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _gw=__import__('hermes_cli.gateway',fromlist=['_get_restart_drain_timeout'])
        _o1=getattr(_gw,'_get_restart_drain_timeout',None)
        def _g():
            if fx.get('raises'): raise RuntimeError('x')
            return fx.get('configured')
        _gw._get_restart_drain_timeout=_g
        try: return str(mod._windows_stop_drain_timeout())
        finally:
            if _o1 is not None: _gw._get_restart_drain_timeout=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
