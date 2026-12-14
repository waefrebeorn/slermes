'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run_startup.py'
    PY_FN='GatewayRunner._finish_startup_restore'
    C_FN='cc1012_finish_startup_restore_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _aio
        async def _w(): return None
        async def _d(): return 0
        _self=_types.SimpleNamespace(_startup_restore_tasks=[],_await_startup_warmup=_w,_drain_startup_restore_queue=_d)
        _r=_aio.run(mod.GatewayRunner._finish_startup_restore(_self))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
