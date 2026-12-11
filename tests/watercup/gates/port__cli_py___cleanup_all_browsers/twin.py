'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_cleanup_all_browsers'
    C_FN='cc773_cleanup_all_browsers_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='browser.session_lifecycle'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.emergency_cleanup_all_sessions=lambda *a,**k: None
        _sys.modules[_key]=_fake
        try:
            mod._cleanup_all_browsers()
            return 'done'
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
