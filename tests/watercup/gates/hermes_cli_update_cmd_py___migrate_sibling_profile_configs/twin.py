'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_config.py'
    PY_FN='_migrate_sibling_profile_configs'
    C_FN='cc807_migrate_sibling_profile_configs_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='hermes_cli.backup'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        _fake._sibling_profile_homes=lambda home: []
        _sys.modules[_key]=_fake
        import hermes_cli as _pkg; _oldattr=getattr(_pkg,'backup',None); _pkg.backup=_fake
        try:
            _r=mod._migrate_sibling_profile_configs()
            return str(_r)
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _pkg.backup=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
