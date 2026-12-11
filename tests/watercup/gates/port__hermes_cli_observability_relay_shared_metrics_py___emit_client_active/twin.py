'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='_emit_client_active'
    C_FN='cc940_emit_client_active_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _th
        _self=_types.SimpleNamespace(_mark=lambda *a,**k: None,_safe=lambda *a,**k: None)
        _sess=_types.SimpleNamespace(lock=_th.Lock(),closing=True)
        _r=mod._Runtime._emit_client_active(_self,_sess)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
