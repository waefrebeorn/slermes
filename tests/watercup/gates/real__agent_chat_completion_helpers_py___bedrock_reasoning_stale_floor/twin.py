'''twin for batch129:_bedrock_reasoning_stale_floor.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_bedrock_reasoning_stale_floor'
    C_FN = 'cc129_bedrock_floor_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import agent.reasoning_timeouts as _rt
        _o1 = _rt.get_reasoning_stale_timeout_floor
        _rt.get_reasoning_stale_timeout_floor = lambda cand: (fx.get('floors') or {}).get(cand)
        try:
            _r = self._mod._bedrock_reasoning_stale_floor(fx.get('model_id'))
            return str(_r)
        finally:
            _rt.get_reasoning_stale_timeout_floor = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
