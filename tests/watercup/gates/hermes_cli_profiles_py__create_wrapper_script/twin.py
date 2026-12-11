'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='create_wrapper_script'
    C_FN='cc974_create_wrapper_script_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        _old=(mod._get_wrapper_dir,mod._wrapper_path)
        mod._get_wrapper_dir=lambda: _P('wrapd_x')
        mod._wrapper_path=lambda c: _P('nope_sub_x/w.bat')
        try:
            _r=mod.create_wrapper_script('nope1')
            return str(_r)
        finally:
            mod._get_wrapper_dir,mod._wrapper_path=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
