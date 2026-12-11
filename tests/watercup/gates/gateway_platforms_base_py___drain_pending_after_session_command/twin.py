'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._drain_pending_after_session_command'
    C_FN='cc677_drain_pending_after_session_command_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _flush(k): return None
        _self=_types.SimpleNamespace(_flush_text_debounce_now=_flush,_pending_messages={},_release_session_guard=lambda k,guard=None: None)
        _asyncio.run(mod.BasePlatformAdapter._drain_pending_after_session_command(_self,'sess1',_asyncio.Event()))
        return 'done'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
