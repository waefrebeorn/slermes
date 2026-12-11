'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_windows_console_window_attached'
    C_FN='cc473_console_attached_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _o1=getattr(mod,'is_windows',None)
        if _o1 is not None: mod.is_windows=lambda: bool(fx.get('is_windows'))
        _fake=_types.ModuleType('ctypes')
        _fake.windll=_types.SimpleNamespace(kernel32=_types.SimpleNamespace(GetConsoleWindow=lambda: 123 if fx.get('has_window') else 0))
        _saved=_sys.modules.get('ctypes'); _sys.modules['ctypes']=_fake
        try:
            _r=mod._windows_console_window_attached(); return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None: mod.is_windows=_o1
            if _saved is None: _sys.modules.pop('ctypes',None)
            else: _sys.modules['ctypes']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
