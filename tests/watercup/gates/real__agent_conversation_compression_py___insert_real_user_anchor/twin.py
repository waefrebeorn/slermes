'''twin for batch103:_insert_real_user_anchor.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_insert_real_user_anchor'
    C_FN = 'cc103_insert_anchor_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import agent.context_compressor as _cx
        import session_rules.turns as _turns
        _od = _turns.drop_stale_api_content
        _turns.drop_stale_api_content = lambda m: (m.pop('api_content', None), m.pop('codex_message_items', None))
        _ora = getattr(_turns, 'record_absorbed_message', None)
        if _ora is not None:
            _turns.record_absorbed_message = lambda *a, **k: None
        _osc = _cx.ContextCompressor._is_context_summary_content
        _cx.ContextCompressor._is_context_summary_content = classmethod(lambda cls, t: bool(fx.get('summary_content')))
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        try:
            _outcome = mod._insert_real_user_anchor(_msgs, _copy.deepcopy(fx.get('anchor') or {}))
            return f"{_outcome}|{_j.dumps(_msgs, sort_keys=True)}"
        finally:
            _cx.ContextCompressor._is_context_summary_content = _osc
            _turns.drop_stale_api_content = _od
            if _ora is not None:
                _turns.record_absorbed_message = _ora


    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
