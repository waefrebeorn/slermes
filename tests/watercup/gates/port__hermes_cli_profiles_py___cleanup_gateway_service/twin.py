'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='_cleanup_gateway_service'
    C_FN='cc971_cleanup_gateway_service_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        import hermes_cli.profiles_service_cleanup as _psc
        _old=_psc.remove_windows_task
        _psc.remove_windows_task=lambda: True
        try:
            _r=mod._cleanup_gateway_service('nope1',_P('nope_p'))
            return str(_r)
        finally:
            _psc.remove_windows_task=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
