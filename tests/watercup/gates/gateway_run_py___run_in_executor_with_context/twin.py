'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._run_in_executor_with_context'
    C_FN='cc992_run_in_executor_with_context_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _aio
        from concurrent.futures import ThreadPoolExecutor as _TPE
        _ex=_TPE(max_workers=1)
        _self=_types.SimpleNamespace(_get_executor=lambda: _ex)
        try:
            _r=_aio.run(mod.GatewayRunner._run_in_executor_with_context(_self,lambda: 'cb1'))
            return str(_r)
        finally:
            _ex.shutdown(wait=True)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
