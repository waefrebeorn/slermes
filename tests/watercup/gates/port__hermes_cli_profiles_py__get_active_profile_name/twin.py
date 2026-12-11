'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='get_active_profile_name'
    C_FN='cc977_get_active_profile_name_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        import hermes_constants as _hc
        _oldh=_hc.get_hermes_home
        _oldd=mod._get_default_hermes_home
        _hc.get_hermes_home=lambda: _P('home1')
        mod._get_default_hermes_home=lambda: _P('home1')
        try:
            _r=mod.get_active_profile_name()
            return str(_r)
        finally:
            _hc.get_hermes_home=_oldh
            mod._get_default_hermes_home=_oldd

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
