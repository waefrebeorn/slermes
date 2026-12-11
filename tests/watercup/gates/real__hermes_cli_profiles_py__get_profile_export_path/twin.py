'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='get_profile_export_path'
    C_FN='cc983_get_profile_export_path_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        import shutil as _sh
        _old=mod._profile_export_directory
        mod._profile_export_directory=lambda: _P('expdir_x')
        try:
            _r=mod.get_profile_export_path('nope1',timestamp='20260101-000000')
            _s=str(_r)
            _sh.rmtree('expdir_x',ignore_errors=True)
            return _s
        finally:
            mod._profile_export_directory=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
