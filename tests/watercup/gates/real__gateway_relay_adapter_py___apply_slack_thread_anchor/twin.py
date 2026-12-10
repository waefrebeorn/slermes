'''twin for batch263:RelayAdapter._apply_slack_thread_anchor.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._apply_slack_thread_anchor'
    C_FN = 'cc263_apply_anchor_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        import json as _j
        _obj._resolve_reply_to_for_send = lambda chat_id, reply_to, metadata: fx.get('resolve_result')
        _obj._platform_by_chat = {fx.get('chat_id') or '': fx.get('platform')}
        _md = _copy.deepcopy(fx.get('metadata') or {})
        _r = _obj._apply_slack_thread_anchor(fx.get('chat_id') or '', fx.get('reply_to'), _md, mirror_key=fx.get('mirror_key') or 'reply_to_message_id')
        return f"{_r if _r is not None else 'None'}|{_j.dumps(_md, sort_keys=True)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
