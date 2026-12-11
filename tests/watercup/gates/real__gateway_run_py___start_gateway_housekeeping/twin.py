'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_start_gateway_housekeeping'
    C_FN='cc1016_start_gateway_housekeeping_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys, threading as _th
        _f1=_types.ModuleType('gateway.run_delivery_queue_watch'); _f1.DRAIN_LABEL='x'; _f1.DeliveryQueueWatch=lambda *a,**k: _types.SimpleNamespace(run=lambda *a,**k: None); _f1.wait_for_next_tick=lambda ev,t: False
        _f2=_types.ModuleType('gateway.run_profile_reconcile'); _f2._mcp_config_reconciler=lambda *a,**k: None; _f2.profile_scoped_chore=lambda *a,**k: (lambda: None)
        _f3=_types.ModuleType('gateway.run_housekeeping_disk')
        for _n in ['housekeeping_media_caches','housekeeping_paste_sweep','housekeeping_settled_results','housekeeping_scratch_prune','maybe_post_auto_prune_prompt']: setattr(_f3,_n,lambda *a,**k: None)
        _f4=_types.ModuleType('hermes_cli.plugins_idle_tasks'); _f4.IdleTaskFence=lambda *a,**k: _types.SimpleNamespace(__enter__=lambda s: s,__exit__=lambda s,*a: None,close=lambda: True)
        _fakes={'gateway.run_delivery_queue_watch':_f1,'gateway.run_profile_reconcile':_f2,'gateway.run_housekeeping_disk':_f3,'hermes_cli.plugins_idle_tasks':_f4}
        _saved={k:_sys.modules.get(k) for k in _fakes}; _sys.modules.update(_fakes)
        _ev=_th.Event(); _ev.set()
        try:
            _r=mod._start_gateway_housekeeping(_ev)
            return str(_r)
        finally:
            for k,v in _saved.items():
                if v is None: _sys.modules.pop(k,None)
                else: _sys.modules[k]=v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
