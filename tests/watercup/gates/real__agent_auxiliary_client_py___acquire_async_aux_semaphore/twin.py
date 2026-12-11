'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_acquire_async_aux_semaphore'
    C_FN='cc853_acquire_async_aux_semaphore_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._acquire_async_aux_semaphore.__globals__
        _old=_g.get('_get_task_max_concurrency'); _g['_get_task_max_concurrency']=lambda task: None
        try:
            _r=mod._acquire_async_aux_semaphore('task1')
            return 'None' if _r is None else str(_r)
        finally: _g['_get_task_max_concurrency']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
