'''twin for batch154:_queue_context_engine_compression_notification.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_queue_context_engine_compression_notification'
    C_FN = 'cc154_queue_notification_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _agent = _types.SimpleNamespace()
        if fx.get('already_pending'):
            _agent._pending_context_engine_compression_notification = lambda: True
        mod._queue_context_engine_compression_notification(
            _agent, new_session_id='n1', old_session_id='o1')
        _pend = getattr(_agent, '_pending_context_engine_compression_notification', None)
        return f"queued|{callable(_pend)}|_pending_context_engine_compression_notification"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
