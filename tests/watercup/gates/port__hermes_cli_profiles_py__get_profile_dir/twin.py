'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='get_profile_dir'
    C_FN='cc977_get_profile_dir_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        _old=mod._get_profiles_root
        mod._get_profiles_root=lambda: _P('proot')
        try:
            _r=mod.get_profile_dir('nope1')
            return str(_r)
        finally:
            mod._get_profiles_root=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
