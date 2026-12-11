'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter.cancel_session_processing'
    C_FN='cc675_cancel_session_processing_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _self=_types.SimpleNamespace(_requeue_counts={},_session_tasks={},_pending_messages={},_expected_cancelled_tasks=set(),_discard_text_debounce=lambda k: None,_release_session_guard=lambda k: None)
        _asyncio.run(mod.BasePlatformAdapter.cancel_session_processing(_self,'sess1'))
        return 'done'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
