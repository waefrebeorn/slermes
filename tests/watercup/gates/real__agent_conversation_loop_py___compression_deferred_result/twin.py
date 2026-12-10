'''twin for batch146:_compression_deferred_result.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_compression_deferred_result'
    C_FN = 'cc146_compression_deferred_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _o1 = mod._partial_turn_result
        _cap = {}
        def _fake(final, messages, api_call_count, failed=False, compression_deferred=False, session_id=None):
            _cap.update(final=final, messages=messages, count=api_call_count, failed=failed,
                        deferred=compression_deferred, session_id=session_id)
            return _cap
        mod._partial_turn_result = _fake
        try:
            _agent = _types.SimpleNamespace(session_id=fx.get('session_id'),
                                            _compression_blocked_transient='guard-x',
                                            _compression_skipped_due_to_lock='holder-y',
                                            _flush_status_buffer=lambda: None)
            mod._compression_deferred_result(_agent, _copy.deepcopy(fx.get('messages') or []),
                                             fx.get('api_call_count') or 0, fx.get('reason') or 'lock')
            return f"{_cap.get('final')}|{_j.dumps(_cap.get('messages'), sort_keys=True)}|{_cap.get('count')}|{_cap.get('failed')}|{_cap.get('deferred')}|{_cap.get('session_id')}"
        finally:
            mod._partial_turn_result = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
