'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_git.py'
    PY_FN='_sync_with_upstream_if_needed'
    C_FN='cc569_sync_upstream_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _saved={}
        def _fake_mod(name,**attrs):
            _m=_types.ModuleType(name)
            for _k,_v in attrs.items(): setattr(_m,_k,_v)
            _saved[name]=_sys.modules.get(name); _sys.modules[name]=_m
            return _m
        _fake_mod('hermes_cli.update_cmd',_count_commits_between=lambda *a,**kw: 0,_has_upstream_remote=lambda cmd,cwd: bool(fx.get('has_upstream')),_no_prompt_git_kwargs=lambda: {},_should_skip_upstream_prompt=lambda: bool(fx.get('skip')))
        _fake_mod('hermes_cli.update_cmd_check',tracking_refspec=lambda *a,**kw: None)
        _fake_mod('hermes_cli.update_custody',run_git=lambda *a,**kw: None)
        _g=mod._sync_with_upstream_if_needed.__globals__
        _o1=_g.get('_offer_upstream_remote')
        if _o1 is not None: _g['_offer_upstream_remote']=lambda cmd,cwd,assume_yes=False,input_fn=None: False
        try: return str(mod._sync_with_upstream_if_needed(['git'],_pl.Path('C:/repo')))
        finally:
            for _n,_v in _saved.items():
                if _v is None: _sys.modules.pop(_n,None)
                else: _sys.modules[_n]=_v
            if _o1 is not None: _g['_offer_upstream_remote']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
