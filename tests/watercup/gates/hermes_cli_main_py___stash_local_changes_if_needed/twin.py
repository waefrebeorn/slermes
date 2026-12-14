'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_stash.py'
    PY_FN='_stash_local_changes_if_needed'
    C_FN='cc567_stash_if_needed_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _fake=_types.ModuleType('hermes_cli.update_cmd_git')
        _fake._git_run=lambda cmd,args,cwd,**kw: _types.SimpleNamespace(returncode=0,stdout='',stderr='')
        _fake._no_move=None
        _saved_m=_sys.modules.get('hermes_cli.update_cmd_git'); _sys.modules['hermes_cli.update_cmd_git']=_fake
        _g=mod._stash_local_changes_if_needed.__globals__
        _o1=_g.get('_scan_local_changes')
        if _o1 is not None: _g['_scan_local_changes']=lambda cmd,cwd,targets=(): None
        try:
            _r=mod._stash_local_changes_if_needed(['git'],_pl.Path('C:/repo'))
            return str(_r) if _r is not None else 'None'
        finally:
            if _saved_m is None: _sys.modules.pop('hermes_cli.update_cmd_git',None)
            else: _sys.modules['hermes_cli.update_cmd_git']=_saved_m
            if _o1 is not None: _g['_scan_local_changes']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
