'''twin for batch137:_record_interrupted_provider_wait.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_record_interrupted_provider_wait'
    C_FN = 'cc137_record_interrupted_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _agent = _types.SimpleNamespace(_consecutive_stale_streams=fx.get('agent_streak'))
        _r = mod._record_interrupted_provider_wait(_agent, fx.get('elapsed') or 0.0, response_started=bool(fx.get('response_started')))
        return f"{_r}|{_agent._consecutive_stale_streams}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
