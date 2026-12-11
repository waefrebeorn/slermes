'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='_profile_bound_backend_pids'
    C_FN='cc969_profile_bound_backend_pids_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys
        from pathlib import Path as _P
        _saved=_sys.modules.get('psutil')
        _sys.modules['psutil']=None
        try:
            _r=mod._profile_bound_backend_pids('nope1',_P('nope_p'))
            return str(_r)
        finally:
            if _saved is None: _sys.modules.pop('psutil',None)
            else: _sys.modules['psutil']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
