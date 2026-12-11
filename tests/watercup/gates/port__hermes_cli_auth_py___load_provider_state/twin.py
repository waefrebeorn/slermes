'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_load_provider_state'
    C_FN='cc750_load_provider_state_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod.__dict__.get('_load_provider_state_with_source')
        mod.__dict__['_load_provider_state_with_source']=lambda s,p: (None,'x')
        try:
            _r=mod._load_provider_state({},'xai')
            return 'None' if _r is None else str(_r)
        finally: mod.__dict__['_load_provider_state_with_source']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
