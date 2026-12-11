'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_windows_gateway_breakaway_state'
    C_FN='cc617_windows_breakaway_state_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os
        from hermes_cli._subprocess_compat import _WINDOWS_GATEWAY_BREAKAWAY_ENV as _ENV
        _g=mod._windows_gateway_breakaway_state.__globals__
        _saved=_g.get('is_windows'); _g['is_windows']=lambda: True
        _os.environ[_ENV]=str(fx.get('val'))
        try:
            _r=mod._windows_gateway_breakaway_state()
            return str(_r) if _r is not None else 'None'
        finally:
            if _saved is not None: _g['is_windows']=_saved
            _os.environ.pop(_ENV,None)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
