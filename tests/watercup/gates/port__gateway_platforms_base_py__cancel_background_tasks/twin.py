'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter.cancel_background_tasks'
    C_FN='cc663_cancel_background_tasks_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _self=_types.SimpleNamespace(_background_tasks=set(),_expected_cancelled_tasks=set(),_text_debounce_store=lambda: {},_session_tasks=set(),_pending_messages={},_active_sessions={},_requeue_counts={})
        _asyncio.run(mod.BasePlatformAdapter.cancel_background_tasks(_self))
        return 'done'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
