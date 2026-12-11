'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_run_planned_stop_watcher'
    C_FN='cc1031_run_planned_stop_watcher_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys, threading as _th, pathlib as _pl
        _fake=_types.ModuleType('gateway.status'); _fake._get_planned_stop_marker_path=lambda: _pl.Path('nope_marker'); _fake.planned_stop_marker_targets_self=lambda p: False
        _saved=_sys.modules.get('gateway.status'); _sys.modules['gateway.status']=_fake
        _ev=_th.Event(); _ev.set()
        try:
            _r=mod._run_planned_stop_watcher(_ev,object(),object(),lambda: None,poll_interval=0.01)
            return str(_r)
        finally:
            if _saved is None: _sys.modules.pop('gateway.status',None)
            else: _sys.modules['gateway.status']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
