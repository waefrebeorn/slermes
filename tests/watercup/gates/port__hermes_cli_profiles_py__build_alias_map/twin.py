'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='build_alias_map'
    C_FN='cc965_build_alias_map_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        _old=mod._get_wrapper_dir
        mod._get_wrapper_dir=lambda: _P('nope_wrap_x')
        try:
            _r=mod.build_alias_map()
            return str(_r)
        finally:
            mod._get_wrapper_dir=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
