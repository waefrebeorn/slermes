'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_read_gateway_runtime_status'
    C_FN='cc604_read_runtime_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, json as _json
        _fake=_types.ModuleType('gateway.status')
        def _read():
            if fx.get('raises'): raise RuntimeError('boom')
            return fx.get('state')
        _fake.read_runtime_status=_read
        _saved=_sys.modules.get('gateway.status'); _sys.modules['gateway.status']=_fake
        try:
            _r=mod._read_gateway_runtime_status()
            return _json.dumps(_r,sort_keys=True) if _r is not None else 'None'
        finally:
            if _saved is None: _sys.modules.pop('gateway.status',None)
            else: _sys.modules['gateway.status']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
