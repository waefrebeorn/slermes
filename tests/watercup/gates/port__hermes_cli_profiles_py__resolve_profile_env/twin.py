'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='resolve_profile_env'
    C_FN='cc980_resolve_profile_env_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        import os as _os
        _oldh=mod._get_default_hermes_home
        _saved=_os.environ.pop('HERMES_HOME',None)
        mod._get_default_hermes_home=lambda: _P('home1')
        try:
            _r=mod.resolve_profile_env('default')
            return str(_r)
        finally:
            mod._get_default_hermes_home=_oldh
            if _saved is not None: _os.environ['HERMES_HOME']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
