'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_maint.py'
    PY_FN='_reload_updated_runtime_modules'
    C_FN='cc798_reload_updated_runtime_modules_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='hermes_cli._old_updater'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.stop_for_relaunch=lambda **k: None; _fake.stop_historical_updater=lambda *a,**k: None
        _sys.modules[_key]=_fake
        import hermes_cli as _pkg; _oldattr=getattr(_pkg,'_old_updater',None); _pkg._old_updater=_fake
        try:
            mod._reload_updated_runtime_modules()
            return 'done'
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _pkg._old_updater=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
