'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='seed_profile_skills'
    C_FN='cc981_seed_profile_skills_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        import types as _types, subprocess as _sp
        _old=_sp.run
        _sp.run=lambda *a,**k: _types.SimpleNamespace(returncode=1,stdout='',stderr='errx')
        try:
            _r=mod.seed_profile_skills(_P('nope_p'),quiet=True)
            return str(_r)
        finally:
            _sp.run=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
