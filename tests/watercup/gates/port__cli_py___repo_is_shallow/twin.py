'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/worktree_ops.py'
    PY_FN='_repo_is_shallow'
    C_FN='cc452_repo_is_shallow_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _gl=mod._repo_is_shallow.__globals__
        _o1=_gl.get('_git_out')
        def _go(args,path,timeout=5):
            if fx.get('raises'): raise RuntimeError('x')
            return fx.get('out') or ''
        _gl['_git_out']=_go
        try: return str(mod._repo_is_shallow('C:/repo'))
        finally:
            if _o1 is not None: _gl['_git_out']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
