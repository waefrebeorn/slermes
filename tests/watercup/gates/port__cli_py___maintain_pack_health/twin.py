'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/worktree_ops.py'
    PY_FN='_maintain_pack_health'
    C_FN='cc775_maintain_pack_health_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._maintain_pack_health.__globals__
        _old=_g.get('common_git_dir')
        _g['common_git_dir']=lambda r: None
        try:
            mod._maintain_pack_health('repo')
            return 'done'
        finally: _g['common_git_dir']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
