'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/config.py'
    PY_FN='reload_env'
    C_FN='cc1128_reload_env_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os, warnings as _w
        _w.filterwarnings('ignore')
        _os.environ['HERMES_HOME']='C:/Users/eman5/AppData/Local/hermes/cache/scratch/nope_home2'
        _os.environ.pop('NOPE_XYZ',None)
        mod.load_env=lambda: {'NOPE_XYZ':'v1'}
        mod.OPTIONAL_ENV_VARS=set()
        mod._EXTRA_ENV_KEYS=set()
        import hermes_cli.config_env_routing as _cer
        _cer.loaded_plugin_env=lambda: set()
        try:
            _r=mod.reload_env()
            return str(_r)
        except Exception as _e:
            return 'ERROR:'+type(_e).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
