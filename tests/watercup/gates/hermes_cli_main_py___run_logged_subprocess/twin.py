'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd.py'
    PY_FN='_run_logged_subprocess'
    C_FN='cc565_run_logged_subprocess_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, subprocess as _sp
        _fake=_types.ModuleType('hermes_cli._subprocess_compat')
        _fake.kill_process_tree=lambda p: None; _fake.windows_hide_flags=lambda: 0
        _saved_m=_sys.modules.get('hermes_cli._subprocess_compat'); _sys.modules['hermes_cli._subprocess_compat']=_fake
        _o1=getattr(mod,'_log_only_write',None)
        if _o1 is not None: mod._log_only_write=lambda text: None
        class _Out:
            def __init__(self): self._done=False
            def read1(self,n):
                if self._done: return b''
                self._done=True; return (fx.get('out') or '').encode('utf-8')
            def close(self): pass
        class _Proc:
            def __init__(self): self.stdout=_Out()
            def wait(self,timeout=None): return int(fx.get('rc') or 0)
        _o2=getattr(mod,'subprocess',None) or _sp
        _saved_popen=getattr(_o2,'Popen',None)
        if _saved_popen is not None: _o2.Popen=lambda cmd,**kw: _Proc()
        try:
            _r=mod._run_logged_subprocess(['cmd'])
            return f"{_r.returncode}|{_r.stdout}"
        finally:
            if _saved_m is None: _sys.modules.pop('hermes_cli._subprocess_compat',None)
            else: _sys.modules['hermes_cli._subprocess_compat']=_saved_m
            if _o1 is not None: mod._log_only_write=_o1
            if _saved_popen is not None: _o2.Popen=_saved_popen

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
