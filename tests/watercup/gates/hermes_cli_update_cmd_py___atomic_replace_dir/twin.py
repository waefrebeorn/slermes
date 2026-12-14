'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_zip.py'
    PY_FN='_atomic_replace_dir'
    C_FN='cc806_atomic_replace_dir_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _rec=[]
        import hermes_cli.update_cmd_zip as _zip
        _oldstage=_zip._stage_replacement; _zip._stage_replacement=lambda src,dst: 'stage1'
        _oldcommit=_zip._commit_staged_replacements; _zip._commit_staged_replacements=lambda staged,**k: _rec.extend(staged)
        _olds={}
        for _k,_v in [('_commit_staged_replacements',lambda staged,**k: _rec.extend(staged))]:
            _olds[_k]=getattr(mod,_k,None); setattr(mod,_k,_v)
        try:
            mod._atomic_replace_dir('srcx','dstx')
            return f"{_rec[0][0]}|{_rec[0][1]}"
        finally:
            _zip._stage_replacement=_oldstage; _zip._commit_staged_replacements=_oldcommit
            for _k in _olds: setattr(mod,_k,_olds[_k])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
