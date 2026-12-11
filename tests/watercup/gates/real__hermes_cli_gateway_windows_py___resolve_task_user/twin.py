'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway_windows.py'
    PY_FN='_resolve_task_user'
    C_FN='cc449_resolve_task_user_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os
        _saved=dict(_os.environ)
        for _k,_v in [('USERNAME',fx.get('username')),('USER',fx.get('user')),('LOGNAME',fx.get('logname')),('USERDOMAIN',fx.get('domain'))]:
            if _v is None: _os.environ.pop(_k,None)
            else: _os.environ[_k]=_v
        try:
            _r=mod._resolve_task_user(); return _r if _r is not None else 'None'
        finally:
            _os.environ.clear(); _os.environ.update(_saved)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
