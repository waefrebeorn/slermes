'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='get_launchd_plist_path'
    C_FN='cc622_launchd_plist_path_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _pwd=_types.ModuleType('pwd')
        def _raise(uid): raise KeyError(uid)
        _pwd.getpwuid=_raise
        _saved_pwd=_sys.modules.get('pwd'); _sys.modules['pwd']=_pwd
        _fake=_types.ModuleType('hermes_constants')
        _fake.get_real_home=lambda: str(fx.get('home'))
        _saved=_sys.modules.get('hermes_constants'); _sys.modules['hermes_constants']=_fake
        _g=mod.get_launchd_plist_path.__globals__
        _saved2=_g.get('_profile_suffix'); _g['_profile_suffix']=lambda: str(fx.get('suffix'))
        _saved_os=_g.get('os'); _g['os']=_types.SimpleNamespace(getuid=lambda: 501)
        try: return str(mod.get_launchd_plist_path())
        finally:
            if _saved2 is not None: _g['_profile_suffix']=_saved2
            if _saved_os is not None: _g['os']=_saved_os
            if _saved is None: _sys.modules.pop('hermes_constants',None)
            else: _sys.modules['hermes_constants']=_saved
            if _saved_pwd is None: _sys.modules.pop('pwd',None)
            else: _sys.modules['pwd']=_saved_pwd

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
