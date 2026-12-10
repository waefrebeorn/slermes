'''twin for batch138:_consume_ephemeral_reasoning_off.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_consume_ephemeral_reasoning_off'
    C_FN = 'cc138_consume_ephemeral_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import types as _types
        _agent = _types.SimpleNamespace(_ephemeral_reasoning_off=bool(fx.get('flag')))
        _r = self._mod._consume_ephemeral_reasoning_off(_agent)
        return f"{_r}|{_agent._ephemeral_reasoning_off}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
