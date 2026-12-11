'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._warm_turn_prerequisites'
    C_FN='cc1001_warm_turn_prerequisites_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _aio
        async def _probe(fn): return 0
        _self=_types.SimpleNamespace(_run_boot_probe_in_launch_scope=_probe)
        _r=_aio.run(mod.GatewayRunner._warm_turn_prerequisites(_self))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
