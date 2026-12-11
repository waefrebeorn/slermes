'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_get_parent_pid'
    C_FN='cc473_get_parent_pid_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, shutil as _sh, subprocess as _sp
        _fake=_types.ModuleType('psutil')
        class _P:
            def __init__(self,pid): pass
            def ppid(self): return fx.get('ppid')
        kind=fx.get('psutil_kind') or 'ok'
        if kind=='raise':
            class _Bad:
                def __init__(self,pid): raise RuntimeError('x')
            _fake.Process=_Bad
        elif kind=='import':
            _fake=None
        else:
            _fake.Process=_P
        _saved=_sys.modules.get('psutil')
        if _fake is None: _sys.modules.pop('psutil',None)
        else: _sys.modules['psutil']=_fake
        _o_win=getattr(mod,'is_windows',None)
        if _o_win is not None: mod.is_windows=lambda: bool(fx.get('is_windows'))
        _o_which=_sh.which; _sh.which=lambda x: '/bin/ps' if fx.get('has_ps') else None
        _o_run=_sp.run
        def _fake_run(args,timeout=5,**kw):
            return _types.SimpleNamespace(returncode=int(fx.get('ps_rc') or 0),stdout=fx.get('ps_stdout') or '')
        _sp.run=_fake_run
        try:
            _r=mod._get_parent_pid(int(fx.get('pid') or 0))
            return str(_r) if _r is not None else 'None'
        finally:
            if _saved is None: _sys.modules.pop('psutil',None)
            else: _sys.modules['psutil']=_saved
            if _o_win is not None: mod.is_windows=_o_win
            _sh.which=_o_which; _sp.run=_o_run

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
