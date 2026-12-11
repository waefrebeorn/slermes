'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='_run_send_pass'
    C_FN='cc963_run_send_pass_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, hermes_cli.observability.shared_metrics_sender as _sm
        class _Fake:
            def __init__(self,*a,**k): pass
            def send_pending(self): return None
        _old=_sm.SharedMetricsSender
        _sm.SharedMetricsSender=_Fake
        _self=_types.SimpleNamespace(_guarded=lambda *a,**k: None,subscriber=_types.SimpleNamespace(store=object()))
        try:
            _r=mod._Runtime._run_send_pass(_self,'ep1')
            return str(_r)
        finally:
            _sm.SharedMetricsSender=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
