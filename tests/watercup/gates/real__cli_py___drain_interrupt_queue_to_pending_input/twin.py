'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_drain_interrupt_queue_to_pending_input'
    C_FN='cc466_drain_interrupt_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import queue as _q
        _self=mod.HermesCLI.__new__(mod.HermesCLI)
        _self._interrupt_queue=_q.Queue()
        for _x in (fx.get('queue') or []): _self._interrupt_queue.put(_x)
        _self._pending_input=_q.Queue()
        _self._drain_interrupt_queue_to_pending_input()
        _out=[]
        while not _self._pending_input.empty(): _out.append(_self._pending_input.get_nowait())
        return str(_out)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
