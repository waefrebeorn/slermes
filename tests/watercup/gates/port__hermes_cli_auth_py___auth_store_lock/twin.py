'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_auth_store_lock'
    C_FN='cc751_auth_store_lock_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import contextlib as _cl, pathlib as _pl
        _old=mod.__dict__.get('_file_lock')
        mod.__dict__['_file_lock']=lambda *a,**k: _cl.nullcontext()
        try:
            with mod._auth_store_lock(target_path=_pl.Path('auth.json')):
                pass
            return 'done'
        finally: mod.__dict__['_file_lock']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
