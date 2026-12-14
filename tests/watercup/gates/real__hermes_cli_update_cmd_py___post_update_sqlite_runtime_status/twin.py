'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_maint.py'
    PY_FN='_post_update_sqlite_runtime_status'
    C_FN='cc802_post_update_sqlite_runtime_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='hermes_cli.sqlite_runtime'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.probe_sqlite_runtime=lambda p: _types.SimpleNamespace(wal_reset_vulnerable=False)
        _sys.modules[_key]=_fake
        import hermes_cli as _pkg; _oldattr=getattr(_pkg,'sqlite_runtime',None); _pkg.sqlite_runtime=_fake
        try:
            _ok,_info=mod._post_update_sqlite_runtime_status()
            return f"{_ok}|{_info.wal_reset_vulnerable}"
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _pkg.sqlite_runtime=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
