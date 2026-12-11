'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='start'
    C_FN='cc997_start_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _aio
        async def _impl(): return True
        async def _flush(): return None
        _self=_types.SimpleNamespace(_start_impl=_impl,_start_flush_runtime_status=_flush)
        _r=_aio.run(mod.GatewayRunner.start(_self))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
