'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._classify_completion_target'
    C_FN='cc1004_classify_completion_target_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _aio
        async def _owner(p,s=''): return ('deliver',)
        _self=_types.SimpleNamespace(_classify_completion_owner=_owner)
        _r=_aio.run(mod.GatewayRunner._classify_completion_target(_self,'p1'))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
