'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._resolve_profile_home_for_source'
    C_FN='cc989_resolve_profile_home_for_source_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        from pathlib import Path as _P
        _fake=_types.ModuleType('gateway.run_profile_home')
        _fake.resolve_profile_home_for_source=lambda s,src: _P('home9')
        _saved=_sys.modules.get('gateway.run_profile_home')
        _sys.modules['gateway.run_profile_home']=_fake
        try:
            _r=mod.GatewayRunner._resolve_profile_home_for_source(object(),object())
            return str(_r)
        finally:
            if _saved is None: _sys.modules.pop('gateway.run_profile_home',None)
            else: _sys.modules['gateway.run_profile_home']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
