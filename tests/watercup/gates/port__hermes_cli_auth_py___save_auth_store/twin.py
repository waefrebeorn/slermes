'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_save_auth_store'
    C_FN='cc755_save_auth_store_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _old=mod.__dict__.get('_save_private_json')
        mod.__dict__['_save_private_json']=lambda *a,**k: None
        try:
            _r=mod._save_auth_store({},target_path=_pl.Path('auth.json'))
            return str(_r).replace(chr(92),'/')
        finally: mod.__dict__['_save_private_json']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
