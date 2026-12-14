'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway_launchd.py'
    PY_FN='wait_for_launchd_gateway_supervision'
    C_FN='cc620_wait_launchd_supervision_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.wait_for_launchd_gateway_supervision.__globals__
        _saved=_g.get('_gw')
        _fake=_types.SimpleNamespace(_launchd_unsupported_marker_exists=lambda: bool(fx.get('marker')))
        if _saved is not None: _g['_gw']=lambda: _fake
        try: return str(mod.wait_for_launchd_gateway_supervision(timeout=0.1))
        finally:
            if _saved is not None: _g['_gw']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
