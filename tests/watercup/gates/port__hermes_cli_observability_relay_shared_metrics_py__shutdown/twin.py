'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='shutdown'
    C_FN='cc945_shutdown_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, contextlib as _cl
        _old=mod.enabled
        mod.enabled=lambda: False
        _self=_types.SimpleNamespace(_owner_scope=lambda: _cl.nullcontext(),_registered=False)
        try:
            _r=mod._Runtime.shutdown(_self)
            return str(_r)
        finally:
            mod.enabled=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
