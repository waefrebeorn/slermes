'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._release_platform_lock'
    C_FN='cc538_release_platform_lock_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_platform_lock_scope=str(fx.get('scope')))
        if fx.get('has_identity'):
            _self._platform_lock_identity=str(fx.get('identity'))
        mod.BasePlatformAdapter._release_platform_lock(_self)
        _v=getattr(_self,'_platform_lock_identity',None)
        return (str(_self._platform_lock_scope)+'|'+str(fx.get('identity'))+'|True') if _self._platform_lock_identity is None else 'still'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
