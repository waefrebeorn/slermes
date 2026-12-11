'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='gateway_setup'
    C_FN='cc626_gateway_setup_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.gateway_setup.__globals__
        _saved=_g.get('_gw')
        _fake=_types.SimpleNamespace(is_managed=lambda: bool(fx.get('managed')),managed_error=lambda what: None)
        if _saved is not None: _g['_gw']=lambda: _fake
        try:
            mod.gateway_setup()
            return 'done'
        finally:
            if _saved is not None: _g['_gw']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
