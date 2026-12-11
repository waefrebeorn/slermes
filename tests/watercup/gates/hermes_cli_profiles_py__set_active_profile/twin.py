'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='set_active_profile'
    C_FN='cc975_set_active_profile_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        import shutil as _sh
        _old=mod._get_active_profile_path
        mod._get_active_profile_path=lambda: _P('nope_p/active_profile')
        try:
            _r=mod.set_active_profile('default')
            _sh.rmtree('nope_p',ignore_errors=True)
            return str(_r)
        finally:
            mod._get_active_profile_path=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
