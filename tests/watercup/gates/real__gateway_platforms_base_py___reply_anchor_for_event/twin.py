'''twin for batch242:_reply_anchor_for_event.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_reply_anchor_for_event'
    C_FN = 'cc242_reply_anchor_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _src = _types.SimpleNamespace(
            thread_id=fx.get('thread_id'), platform=fx.get('platform_value'),
            scope_id=fx.get('scope_id'), chat_type=fx.get('chat_type'),
            message_id=fx.get('message_id'), profile=fx.get('profile')) if fx.get('has_source') else None
        _ev = _types.SimpleNamespace(
            source=_src, reply_anchor_override=fx.get('override'),
            internal=bool(fx.get('internal')),
            raw_message=({'_hermes_no_thread_response': True} if fx.get('raw_no_thread') else None),
            message_id=fx.get('message_id'), reply_to_message_id=fx.get('reply_to_message_id'))
        _o1 = getattr(mod, '_registered_trait', None)
        if _o1 is not None:
            mod._registered_trait = lambda *a, **k: bool(fx.get('trait'))
        try:
            _r = mod._reply_anchor_for_event(_ev)
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None:
                mod._registered_trait = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
