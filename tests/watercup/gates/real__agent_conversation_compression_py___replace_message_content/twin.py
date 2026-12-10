'''twin for batch103:_replace_message_content.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_replace_message_content'
    C_FN = 'cc103_replace_content_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import session_rules.turns as _turns
        _od = _turns.drop_stale_api_content
        _turns.drop_stale_api_content = lambda m: (m.pop('api_content', None), m.pop('codex_message_items', None))
        _ora = getattr(_turns, 'record_absorbed_message', None)
        if _ora is not None:
            _turns.record_absorbed_message = lambda *a, **k: None
        _msg = _copy.deepcopy(fx.get('message') or {})
        try:
            mod._replace_message_content(_msg, _copy.deepcopy(fx.get('content')))
            return _j.dumps(_msg, sort_keys=True)
        finally:
            _turns.drop_stale_api_content = _od
            if _ora is not None:
                _turns.record_absorbed_message = _ora

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
