'''twin for batch95:tool_result_id_variants.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'session_rules/turns.py'
    PY_FN = 'tool_result_id_variants'
    C_FN = 'ms95_result_variants_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from session_rules.turns import tool_result_id_variants as _f
        import json as _j
        return _j.dumps(sorted(_f(fx.get('tool_call_id'))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
