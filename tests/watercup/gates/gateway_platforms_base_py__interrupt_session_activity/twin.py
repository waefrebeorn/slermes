'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter.interrupt_session_activity'
    C_FN='cc664_interrupt_session_activity_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _noop(*a,**k): return None
        _self=_types.SimpleNamespace(_active_sessions={},_stop_typing_quietly=_noop)
        _asyncio.run(mod.BasePlatformAdapter.interrupt_session_activity(_self,'sess1','chat1'))
        return 'done'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
