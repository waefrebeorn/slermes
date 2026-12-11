'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_auth_lock_holder_for'
    C_FN='cc761_auth_lock_holder_for_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _old=mod.__dict__.get('_resolved_key')
        mod.__dict__['_resolved_key']=lambda p: 'k'
        try:
            _r=mod._auth_lock_holder_for(_pl.Path('auth.json'))
            return type(_r).__name__
        finally: mod.__dict__['_resolved_key']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
