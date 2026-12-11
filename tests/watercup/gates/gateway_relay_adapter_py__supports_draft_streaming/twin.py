'''twin for batch394:RelayAdapter.supports_draft_streaming.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter.supports_draft_streaming'
    C_FN = 'cc394_supports_draft_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        class _Sub(mod.RelayAdapter):
            def _descriptor_for_chat(self, chat_id):
                return _types.SimpleNamespace(supports_draft_streaming=bool(fx.get('desc_flag')), supported_ops=fx.get('ops'), platform=fx.get('platform') or '')
            def _chat_platform(self, chat_id):
                return fx.get('platform') or ''
            def _slack_unfurl_hints(self, platform):
                return bool(fx.get('unfurl'))
        _self = _Sub.__new__(_Sub)
        _self.descriptor = _types.SimpleNamespace(supports_draft_streaming=bool(fx.get('desc_flag')), supported_ops=fx.get('ops'), platform=fx.get('platform') or '')
        return str(_self.supports_draft_streaming(chat_id='c1'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
