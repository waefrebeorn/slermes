'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_git_repo_root'
    C_FN='cc452_git_repo_root_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _gl=mod._git_repo_root.__globals__
        _o1=_gl.get('_git_out'); _o2=_gl.get('_normalize_git_bash_path')
        def _go(args,path,timeout=5):
            if fx.get('raises'): raise RuntimeError('x')
            return fx.get('out') or ''
        _gl['_git_out']=_go
        _gl['_normalize_git_bash_path']=lambda p: fx.get('normalized')
        try:
            _r=mod._git_repo_root(); return _r if _r is not None else 'None'
        finally:
            if _o1 is not None: _gl['_git_out']=_o1
            if _o2 is not None: _gl['_normalize_git_bash_path']=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
