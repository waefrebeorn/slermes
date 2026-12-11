'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='_send_exported_packages'
    C_FN='cc961_send_exported_packages_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _old=mod._resolved_send_config
        mod._resolved_send_config=lambda: _types.SimpleNamespace(send=False)
        _self=_types.SimpleNamespace(_guarded=lambda *a,**k: None,subscriber=_types.SimpleNamespace(store=object()))
        try:
            _r=mod._Runtime._send_exported_packages(_self)
            return str(_r)
        finally:
            mod._resolved_send_config=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
