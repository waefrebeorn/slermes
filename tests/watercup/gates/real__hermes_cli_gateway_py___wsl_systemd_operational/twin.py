'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_wsl_systemd_operational'
    C_FN='cc617_wsl_systemd_operational_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._wsl_systemd_operational.__globals__
        _saved=_g.get('_systemd_operational'); _g['_systemd_operational']=lambda system=False: bool(fx.get('operational'))
        try: return str(mod._wsl_systemd_operational())
        finally:
            if _saved is not None: _g['_systemd_operational']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
