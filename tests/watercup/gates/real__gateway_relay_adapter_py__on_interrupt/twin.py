'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='on_interrupt'
    C_FN='cc730_on_interrupt_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _isa(*a,**k): return None
        _self=_types.SimpleNamespace(interrupt_session_activity=_isa)
        _asyncio.run(mod.RelayAdapter.on_interrupt(_self,'sess1','chat1'))
        return 'done'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
