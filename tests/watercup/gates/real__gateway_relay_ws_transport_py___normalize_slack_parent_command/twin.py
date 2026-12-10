'''twin for gateway/relay/ws_transport.py:_normalize_slack_parent_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/ws_transport.py'
    PY_FN = '_normalize_slack_parent_command'
    C_FN = 'wt80_normalize_slack_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.commands_platforms as _cp
        from gateway.platforms.event import MessageType as _MT
        _o = _cp.slack_subcommand_map
        _cp.slack_subcommand_map = lambda: dict(fx.get('sub_map') or {})
        try:
            _r = mod._normalize_slack_parent_command(fx.get('text') or '', _MT[(fx.get('message_type') or 'text').upper()])
            return f"{_r[0]}|{_r[1].value}"
        finally:
            _cp.slack_subcommand_map = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
