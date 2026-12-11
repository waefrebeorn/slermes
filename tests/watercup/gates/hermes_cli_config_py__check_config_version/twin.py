'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/config.py'
    PY_FN='check_config_version'
    C_FN='cc1126_check_config_version_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os, warnings as _w
        _w.filterwarnings('ignore')
        _os.environ['HERMES_HOME']='C:/Users/eman5/AppData/Local/hermes/cache/scratch/nope_home3'
        try:
            _r=mod.check_config_version()
            return str(_r)
        except Exception as _e:
            return 'ERROR:'+type(_e).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
