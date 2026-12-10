'''twin for batch160:finalize_context_engine_compression_notification.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = 'finalize_context_engine_compression_notification'
    C_FN = 'cc160_finalize_notification_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _kind = fx.get('pending_kind')
        _agent = _types.SimpleNamespace()
        if _kind == 'callable_true':
            _agent._pending_context_engine_compression_notification = lambda: True
        elif _kind == 'callable_false':
            _agent._pending_context_engine_compression_notification = lambda: False
        elif _kind == 'callable_raises':
            def _boom():
                raise RuntimeError('boom')
            _agent._pending_context_engine_compression_notification = _boom
        elif _kind == 'noncallable':
            _agent._pending_context_engine_compression_notification = 42
        _r = mod.finalize_context_engine_compression_notification(_agent, committed=bool(fx.get('committed')))
        return f"{_r}|{getattr(_agent, '_pending_context_engine_compression_notification', None)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
