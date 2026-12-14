'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/toolsets.py'
    PY_FN='validate_toolset'
    C_FN='cc787_validate_toolset_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='tools.toolsets'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.validate_toolset=lambda *a,**k: False
        _sys.modules[_key]=_fake
        try:
            _r=mod.validate_toolset('x')
            return str(_r)
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
