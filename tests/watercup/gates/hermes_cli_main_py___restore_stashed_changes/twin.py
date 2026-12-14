'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_stash.py'
    PY_FN='_restore_stashed_changes'
    C_FN='cc567_restore_stashed_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _fake=_types.ModuleType('hermes_cli.update_cmd')
        _fake._critical_module_import_failures=lambda cwd,report_runtime_errors=True: []
        _fake._git_untracked_paths=lambda cmd,cwd: None
        _fake._restored_python_paths=lambda cmd,cwd: []
        _fake._validate_python_files_syntax=lambda cwd,paths: (True,None,None)
        _saved_m=_sys.modules.get('hermes_cli.update_cmd'); _sys.modules['hermes_cli.update_cmd']=_fake
        _g=mod._restore_stashed_changes.__globals__
        _o1=_g.get('_record_stash_disposition')
        if _o1 is not None: _g['_record_stash_disposition']=lambda *a,**kw: None
        try: return str(mod._restore_stashed_changes(['git'],_pl.Path('C:/repo'),'stashref'))
        finally:
            if _saved_m is None: _sys.modules.pop('hermes_cli.update_cmd',None)
            else: _sys.modules['hermes_cli.update_cmd']=_saved_m
            if _o1 is not None: _g['_record_stash_disposition']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
