'''twin for batch186:intent_ack_continuation_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/agent_runtime_helpers.py'
    PY_FN = 'intent_ack_continuation_mode'
    C_FN = 'cc186_intent_ack_mode_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _agent = _types.SimpleNamespace(model=fx.get('model'), api_mode=fx.get('api_mode'))
        if fx.get('has_mode'):
            _agent._intent_ack_continuation = _copy.deepcopy(fx.get('mode'))
        return mod.intent_ack_continuation_mode(_agent)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
