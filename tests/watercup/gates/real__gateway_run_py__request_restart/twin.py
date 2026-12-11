'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner.request_restart'
    C_FN='cc1019_request_restart_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys
        _fake=_types.ModuleType('gateway.restart_when_idle'); _fake.request_restart=lambda self,**k: True
        _saved=_sys.modules.get('gateway.restart_when_idle'); _sys.modules['gateway.restart_when_idle']=_fake
        try:
            _r=mod.GatewayRunner.request_restart(_types.SimpleNamespace())
            return str(_r)
        finally:
            if _saved is None: _sys.modules.pop('gateway.restart_when_idle',None)
            else: _sys.modules['gateway.restart_when_idle']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
