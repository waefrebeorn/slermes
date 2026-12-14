'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_shutdown.py'
    PY_FN='_notify_session_finalize'
    C_FN='cc778_notify_session_finalize_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='hermes_cli.lifecycle'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.finalize_session=lambda **k: object(); _fake.session_end_messages=lambda r: []
        _sys.modules[_key]=_fake
        try:
            _r=mod._notify_session_finalize(session_id=None)
            return str(_r)
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
