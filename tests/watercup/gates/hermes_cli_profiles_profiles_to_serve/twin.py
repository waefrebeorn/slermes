'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='profiles_to_serve'
    C_FN='cc966_profiles_to_serve_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        _save=(mod.get_active_profile_name,mod._get_default_hermes_home,mod.profile_is_parked,mod.get_profile_dir)
        mod.get_active_profile_name=lambda: 'default'; mod._get_default_hermes_home=lambda: _P('home1'); mod.profile_is_parked=lambda p: False; mod.get_profile_dir=lambda n: _P('home1')
        try:
            _r=mod.profiles_to_serve(False)
            return str(_r)
        finally:
            mod.get_active_profile_name,mod._get_default_hermes_home,mod.profile_is_parked,mod.get_profile_dir=_save

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
