'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_stash.py'
    PY_FN='_restore_stashed_changes'
    C_FN='cc799_restore_stashed_changes_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _olds={}
        for _k,_v in [('_git_untracked_paths',lambda *a,**k: None),('_record_stash_disposition',lambda *a,**k: None)]:
            _olds[_k]=getattr(mod,_k,None); setattr(mod,_k,_v)
        try:
            _r=mod._restore_stashed_changes(['git'],_pl.Path('.'),'stash@{0}')
            return str(_r)
        finally:
            for _k in _olds: setattr(mod,_k,_olds[_k])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
