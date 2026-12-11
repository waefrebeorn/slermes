'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_logout_default_provider_from_config'
    C_FN='cc753_logout_default_provider_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod.__dict__.get('_get_config_provider')
        mod.__dict__['_get_config_provider']=lambda: None
        try:
            _r=mod._logout_default_provider_from_config()
            return 'None' if _r is None else str(_r)
        finally: mod.__dict__['_get_config_provider']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
