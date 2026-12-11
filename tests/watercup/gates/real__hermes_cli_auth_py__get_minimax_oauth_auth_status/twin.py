'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='get_minimax_oauth_auth_status'
    C_FN='cc762_get_minimax_oauth_auth_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod.__dict__.get('get_provider_auth_state')
        mod.__dict__['get_provider_auth_state']=lambda p: None
        try:
            return str(mod.get_minimax_oauth_auth_status())
        finally: mod.__dict__['get_provider_auth_state']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
