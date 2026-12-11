'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_get_service_pids'
    C_FN='cc599_get_service_pids_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._get_service_pids.__globals__
        _o1=_g.get('supports_systemd_services')
        if _o1 is not None: _g['supports_systemd_services']=lambda: bool(fx.get('supported'))
        try:
            _r=mod._get_service_pids()
            return '{'+', '.join(str(x) for x in sorted(_r))+'}' if _r else 'set()'
        finally:
            if _o1 is not None: _g['supports_systemd_services']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
