'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth_xai.py'
    PY_FN='_write_through_xai_oauth_to_global_root'
    C_FN='cc760_write_through_xai_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod.__dict__.get('_global_auth_file_path')
        mod.__dict__['_global_auth_file_path']=lambda: None
        try:
            mod._write_through_xai_oauth_to_global_root({})
            return 'done'
        finally: mod.__dict__['_global_auth_file_path']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
