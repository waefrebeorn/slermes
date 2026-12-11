'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._run_agent'
    C_FN='cc1032_run_agent_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _aio, contextlib as _cl
        async def _inner(*a,**k): return 'inner1'
        _self=_types.SimpleNamespace(_profile_scope_for_source=lambda s: _cl.nullcontext(),_run_agent_inner=_inner)
        _r=_aio.run(mod.GatewayRunner._run_agent(_self,'hello','',[],object(),'sid1'))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
