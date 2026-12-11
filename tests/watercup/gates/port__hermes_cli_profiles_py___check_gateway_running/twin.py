'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='_check_gateway_running'
    C_FN='cc970_check_gateway_running_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        from pathlib import Path as _P
        _fake=_types.ModuleType('gateway.status')
        _fake.get_running_pid=lambda p,cleanup_stale=False: None
        _fake.resolve_gateway_liveness=lambda **k: _types.SimpleNamespace(running=False)
        _saved=_sys.modules.get('gateway.status')
        _sys.modules['gateway.status']=_fake
        try:
            _r=mod._check_gateway_running(_P('nope_p'))
            return str(_r)
        finally:
            if _saved is None: _sys.modules.pop('gateway.status',None)
            else: _sys.modules['gateway.status']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
