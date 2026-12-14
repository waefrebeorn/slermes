'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run_busy.py'
    PY_FN='GatewayRunner._dispatch_busy_slash_command'
    C_FN='cc1008_dispatch_busy_slash_command_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _aio
        async def _start(ev,qk,src): return 'started1'
        _self=_types.SimpleNamespace(_busy_slash_route=lambda c: ('special','_busy_start_command'),_busy_start_command=_start)
        _r=_aio.run(mod.GatewayRunner._dispatch_busy_slash_command(_self,object(),_types.SimpleNamespace(name='zzz'),'qk1',object()))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
