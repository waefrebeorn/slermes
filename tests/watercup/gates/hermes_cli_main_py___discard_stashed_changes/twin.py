'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_stash.py'
    PY_FN='_discard_stashed_changes'
    C_FN='cc566_discard_stashed_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _fake=_types.ModuleType('hermes_cli.update_cmd_git')
        class _R:
            def __init__(self,rc,stdout=''): self.returncode=rc; self.stderr=''; self.stdout=stdout
        def _gr(cmd,args,cwd,**kw):
            if 'drop' in args: return _R(int(fx.get('drop_rc') or 0))
            return _R(0,stdout=(str(fx.get('selector') or '')+chr(10)))
        _fake._git_run=_gr
        _saved_m=_sys.modules.get('hermes_cli.update_cmd_git'); _sys.modules['hermes_cli.update_cmd_git']=_fake
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _g=mod._discard_stashed_changes.__globals__; _saved['__g_resolve']=_g.get('_resolve_stash_selector'); _g['_resolve_stash_selector']=lambda cmd,cwd,ref: fx.get('selector')
        _patch('_record_stash_disposition',lambda *a,**kw: None)
        try: return str(mod._discard_stashed_changes(['git'],_pl.Path('C:/repo'),'stashref'))
        finally:
            if _saved_m is None: _sys.modules.pop('hermes_cli.update_cmd_git',None)
            else: _sys.modules['hermes_cli.update_cmd_git']=_saved_m
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
