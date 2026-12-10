'''twin for batch136:_reset_stale_streak.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_reset_stale_streak'
    C_FN = 'cc136_reset_stale_streak_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import types as _types
        _agent = _types.SimpleNamespace(_consecutive_stale_streams=fx.get('agent_streak'))
        self._mod._reset_stale_streak(_agent)
        return str(_agent._consecutive_stale_streams)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
