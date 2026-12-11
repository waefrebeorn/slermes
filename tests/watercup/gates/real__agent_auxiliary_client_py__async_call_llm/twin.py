'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='async_call_llm'
    C_FN='cc872_async_call_llm_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        from contextlib import contextmanager as _cm
        @_cm
        def _noop_cm(*a,**k):
            yield
        async def _impl(**k):
            return 'resp1'
        _raw=getattr(mod.async_call_llm,'__wrapped__',mod.async_call_llm)
        _g=_raw.__globals__
        _olds={}
        for _k,_v in [('_acquire_async_aux_semaphore',lambda t: None),('scoped_runtime_main',_noop_cm),('bind_session_data_use',_noop_cm),('_async_call_llm_impl',_impl)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=_asyncio.run(_raw(task='task1',messages=[]))
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
