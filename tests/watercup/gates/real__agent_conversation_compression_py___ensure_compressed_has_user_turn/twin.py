'''twin for batch103:_ensure_compressed_has_user_turn.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_ensure_compressed_has_user_turn'
    C_FN = 'cc103_ensure_user_turn_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import agent.context_compressor as _cx
        import agent.conversation_compression_reply_anchor as _ra
        import session_rules.turns as _turns
        _od = _turns.drop_stale_api_content
        _turns.drop_stale_api_content = lambda m: (m.pop('api_content', None), m.pop('codex_message_items', None))
        _ora = getattr(_turns, 'record_absorbed_message', None)
        if _ora is not None:
            _turns.record_absorbed_message = lambda *a, **k: None
        _os1 = mod._is_real_user_message
        _os2 = mod._compressed_has_busy_steer
        _os3 = _cx.ContextCompressor._has_merged_inflight_replay
        _os4 = _cx.ContextCompressor._is_context_summary_content
        _os5 = _cx._fresh_compaction_message_copy
        _os6 = _ra._continuation_marker_outcome
        mod._is_real_user_message = lambda m: bool(m.get('_real')) if isinstance(m, dict) else False
        mod._compressed_has_busy_steer = lambda msgs: bool(fx.get('busy'))
        _cx.ContextCompressor._has_merged_inflight_replay = classmethod(lambda cls, m: bool(fx.get('inflight')))
        _cx.ContextCompressor._is_context_summary_content = classmethod(lambda cls, t: bool(fx.get('summary_content')))
        _cx._fresh_compaction_message_copy = lambda m: _copy.deepcopy(m)
        _ra._continuation_marker_outcome = lambda orig, comp: fx.get('continuation_outcome')
        try:
            return mod._ensure_compressed_has_user_turn(
                _copy.deepcopy(fx.get('original') or []), _copy.deepcopy(fx.get('compressed') or []))
        finally:
            mod._is_real_user_message = _os1
            mod._compressed_has_busy_steer = _os2
            _cx.ContextCompressor._has_merged_inflight_replay = _os3
            _cx.ContextCompressor._is_context_summary_content = _os4
            _cx._fresh_compaction_message_copy = _os5
            _ra._continuation_marker_outcome = _os6
            _turns.drop_stale_api_content = _od
            if _ora is not None:
                _turns.record_absorbed_message = _ora

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
