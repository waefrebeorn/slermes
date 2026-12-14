'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_git.py'
    PY_FN='_sync_with_upstream_if_needed'
    C_FN='cc810_sync_with_upstream_if_needed_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _olds={}
        for _k,_v in [('_has_upstream_remote',lambda *a,**k: False),('_should_skip_upstream_prompt',lambda *a,**k: True)]:
            _olds[_k]=getattr(mod,_k,None); setattr(mod,_k,_v)
        try:
            _r=mod._sync_with_upstream_if_needed(['git'],_pl.Path('.'))
            return str(_r)
        finally:
            for _k in _olds: setattr(mod,_k,_olds[_k])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
