'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='list_profiles'
    C_FN='cc979_list_profiles_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        _old=(mod._get_default_hermes_home,mod._iter_named_profile_dirs)
        mod._get_default_hermes_home=lambda: _P('nope_home_x')
        mod._iter_named_profile_dirs=lambda: []
        try:
            _r=mod.list_profiles()
            return str(_r)
        finally:
            mod._get_default_hermes_home,mod._iter_named_profile_dirs=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
