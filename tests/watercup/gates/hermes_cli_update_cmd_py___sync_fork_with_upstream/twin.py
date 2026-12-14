'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_git.py'
    PY_FN='_sync_fork_with_upstream'
    C_FN='cc807_sync_fork_with_upstream_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _g=mod._sync_fork_with_upstream.__globals__
        _old=_g.get('_git_ok'); _g['_git_ok']=lambda *a,**k: True
        try:
            _r=mod._sync_fork_with_upstream(['git'],_pl.Path('.'))
            return str(_r)
        finally: _g['_git_ok']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
