'''twin for batch262:RelayAdapter._resolve_reply_to_for_send.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._resolve_reply_to_for_send'
    C_FN = 'cc262_resolve_reply_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _obj._platform_by_chat = dict(fx.get('platform_by_chat') or {})
        _obj._chat_type_by_chat = dict(fx.get('chat_type_by_chat') or {})
        _obj._effective_reply_in_thread = lambda: bool(fx.get('reply_in_thread'))
        _r = _obj._resolve_reply_to_for_send(fx.get('chat_id') or '', fx.get('reply_to'), _copy.deepcopy(fx.get('metadata')))
        return str(_r) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
