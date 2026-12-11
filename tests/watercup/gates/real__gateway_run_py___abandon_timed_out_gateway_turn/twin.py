'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_abandon_timed_out_gateway_turn'
    C_FN='cc999_abandon_timed_out_gateway_turn_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import threading as _th
        _done=_th.Event(); _done.set()
        _r=mod._abandon_timed_out_gateway_turn(agent_holder=[],task_id='t1',process_baseline=set(),worker_done=_done,timeout_fired=_th.Event(),cleanup_lock=_th.Lock())
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
