'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='_clone_all_copytree_ignore'
    C_FN='cc968_clone_all_copytree_ignore_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        _old=mod._get_default_hermes_home
        mod._get_default_hermes_home=lambda: _P('defhome')
        try:
            _ig=mod._clone_all_copytree_ignore(_P('srchome'))
            _r=_ig('srchome',[])
            return str(_r)
        finally:
            mod._get_default_hermes_home=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
