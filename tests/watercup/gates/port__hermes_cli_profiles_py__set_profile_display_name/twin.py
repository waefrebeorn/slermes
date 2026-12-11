'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='set_profile_display_name'
    C_FN='cc981_set_profile_display_name_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        _old=(mod._existing_profile_dir,mod.write_profile_meta)
        mod._existing_profile_dir=lambda n: ('nope1',_P('nope_p'))
        mod.write_profile_meta=lambda *a,**k: None
        try:
            _r=mod.set_profile_display_name('nope1',' My Name ')
            return str(_r)
        finally:
            mod._existing_profile_dir,mod.write_profile_meta=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
