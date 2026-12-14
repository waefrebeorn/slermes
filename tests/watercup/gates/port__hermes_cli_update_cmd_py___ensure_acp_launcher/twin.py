'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_maint.py'
    PY_FN='_ensure_acp_launcher'
    C_FN='cc796_ensure_acp_launcher_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _rec=[]
        _key='hermes_cli._launchers'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.expose_cli=lambda root: _rec.append(str(root))
        _sys.modules[_key]=_fake
        import hermes_cli as _pkg; _oldattr=getattr(_pkg,'_launchers',None); _pkg._launchers=_fake
        _oldm=mod._m; mod._m=lambda: _types.SimpleNamespace(PROJECT_ROOT='root1')
        try:
            mod._ensure_acp_launcher()
            return _rec[0]
        finally:
            mod._m=_oldm
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _pkg._launchers=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
