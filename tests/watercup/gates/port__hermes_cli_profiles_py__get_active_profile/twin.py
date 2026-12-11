'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='get_active_profile'
    C_FN='cc978_get_active_profile_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        _old=mod._get_active_profile_path
        mod._get_active_profile_path=lambda: _P('nope_p/active_profile')
        try:
            _r=mod.get_active_profile()
            return str(_r)
        finally:
            mod._get_active_profile_path=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
