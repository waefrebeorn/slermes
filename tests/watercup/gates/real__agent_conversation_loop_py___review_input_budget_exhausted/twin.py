'''twin for batch141:_review_input_budget_exhausted.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_review_input_budget_exhausted'
    C_FN = 'cc141_review_input_exhausted_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import types as _types
        _agent = _types.SimpleNamespace(_review_input_token_budget=fx.get('budget'), session_input_tokens=fx.get('used'))
        return str(self._mod._review_input_budget_exhausted(_agent))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
