'''twin for batch101:_content_text_for_contains.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'session_rules/turns.py'
    PY_FN = '_content_text_for_contains'
    C_FN = 'cc101_content_text_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from session_rules.turns import _content_text_for_contains as _f
        import copy as _copy
        return _f(_copy.deepcopy(fx.get('content')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
