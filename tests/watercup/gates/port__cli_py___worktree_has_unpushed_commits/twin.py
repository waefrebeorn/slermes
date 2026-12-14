'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/worktree_ops.py'
    PY_FN='_worktree_has_unpushed_commits'
    C_FN='cc785_worktree_has_unpushed_commits_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._worktree_has_unpushed_commits.__globals__
        _old=_g.get('_git_out')
        _g['_git_out']=lambda *a,**k: None
        try:
            _r=mod._worktree_has_unpushed_commits('wt')
            return str(_r)
        finally: _g['_git_out']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
