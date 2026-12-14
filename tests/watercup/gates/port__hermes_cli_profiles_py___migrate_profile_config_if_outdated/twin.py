'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles_config.py'
    PY_FN='_migrate_profile_config_if_outdated'
    C_FN='cc973_migrate_profile_config_if_outdated_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        _old=getattr(mod,'supports_file_tooling',None)
        mod.supports_file_tooling=lambda: False
        try:
            _r=mod._migrate_profile_config_if_outdated(_P('nope_p'))
            return str(_r)
        finally:
            if _old is None: del mod.supports_file_tooling
            else: mod.supports_file_tooling=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
