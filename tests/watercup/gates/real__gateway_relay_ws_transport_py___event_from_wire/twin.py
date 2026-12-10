'''twin for gateway/relay/ws_transport.py:_event_from_wire.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/ws_transport.py'
    PY_FN = '_event_from_wire'
    C_FN = 'wt82_event_from_wire_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import hermes_cli.commands_platforms as _cp
        _o = _cp.slack_subcommand_map
        _cp.slack_subcommand_map = lambda: dict(fx.get('sub_map') or {})
        try:
            ev = mod._event_from_wire(_copy.deepcopy(fx.get('raw') or {}))
        finally:
            _cp.slack_subcommand_map = _o
        def _ps(v):
            return v if isinstance(v, str) else str(v)
        _pr = ev.prompt_response
        _pieces = [
            _ps(ev.text), ev.message_type.value, ev.source.platform.value,
            _ps(ev.source.user_name), _ps(ev.source.chat_id),
            _j.dumps(ev.media_urls), _j.dumps(ev.media_types), _j.dumps(ev.media_filenames),
            _ps(ev.channel_context), _ps(ev.reply_to_text), _ps(ev.reply_to_author_name),
            str(ev.reply_to_is_own_message),
            _j.dumps(_pr, sort_keys=True) if isinstance(_pr, dict) else "None",
        ]
        return "|".join(_pieces)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
