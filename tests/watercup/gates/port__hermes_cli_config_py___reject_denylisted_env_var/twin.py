'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/config_providers.py'
    PY_FN='_normalize_custom_provider_entry'
    C_FN='cc1128_reject_denylisted_env_var_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os, warnings as _w
        _w.filterwarnings('ignore')
        try:
            _r=getattr(mod,'_reject_denylisted_env_var')('X')
            return str(_r)
        except Exception as _e:
            return 'ERROR:'+type(_e).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
