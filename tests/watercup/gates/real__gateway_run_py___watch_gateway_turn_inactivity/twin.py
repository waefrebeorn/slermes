'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_watch_gateway_turn_inactivity'
    C_FN='cc1018_watch_gateway_turn_inactivity_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import threading as _th
        _wd=_th.Event(); _wd.set()
        _r=mod._watch_gateway_turn_inactivity(agent_holder=[],task_id='t1',process_baseline=None,timeout=1.0,worker_done=_wd,timeout_fired=_th.Event(),cleanup_lock=_th.Lock())
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
