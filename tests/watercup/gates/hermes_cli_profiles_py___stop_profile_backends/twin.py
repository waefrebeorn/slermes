'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='_stop_profile_backends'
    C_FN='cc970_stop_profile_backends_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        _old=mod._profile_bound_backend_pids
        mod._profile_bound_backend_pids=lambda c,p: []
        try:
            _r=mod._stop_profile_backends('nope1',_P('nope_p'))
            return str(_r)
        finally:
            mod._profile_bound_backend_pids=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
