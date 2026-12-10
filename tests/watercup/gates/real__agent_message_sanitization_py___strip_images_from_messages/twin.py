'''twin for batch98:_strip_images_from_messages.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/message_sanitization.py'
    PY_FN = '_strip_images_from_messages'
    C_FN = 'ms98_strip_images_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import session_rules.turns as _turns
        _o = _turns.drop_stale_api_content
        def _seam(msg):
            msg.pop('api_content', None)
            msg.pop('codex_message_items', None)
        _turns.drop_stale_api_content = _seam
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        try:
            _found = mod._strip_images_from_messages(_msgs)
            return f"{_found}|{_j.dumps(_msgs, sort_keys=True)}"
        finally:
            _turns.drop_stale_api_content = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
