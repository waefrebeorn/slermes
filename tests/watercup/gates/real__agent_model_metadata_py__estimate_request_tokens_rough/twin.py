'''twin for batch94:estimate_request_tokens_rough.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/model_metadata.py'
    PY_FN = 'estimate_request_tokens_rough'
    C_FN = 'mm94_estimate_request_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o = mod.unpriced_replay_fields
        mod.unpriced_replay_fields = lambda: set(fx.get('unpriced') or [])
        import copy as _copy
        import agent.image_token_cost as _itc
        _o2 = _itc.current_image_token_cost
        _itc.current_image_token_cost = lambda: int(fx.get('image_cost') or 0)
        try:
            return str(mod.estimate_request_tokens_rough(
                _copy.deepcopy(fx.get('messages') or []), system_prompt=fx.get('system_prompt') or '',
                tools=_copy.deepcopy(fx.get('tools')), charge_stale_thinking=bool(fx.get('charge_stale', True))))
        finally:
            mod.unpriced_replay_fields = _o
            _itc.current_image_token_cost = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
