'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_load_global_auth_store'
    C_FN='cc750_load_global_auth_store_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod.__dict__.get('_global_auth_file_path')
        mod.__dict__['_global_auth_file_path']=lambda: None
        try:
            _r=mod._load_global_auth_store()
            return str(_r)
        finally: mod.__dict__['_global_auth_file_path']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
