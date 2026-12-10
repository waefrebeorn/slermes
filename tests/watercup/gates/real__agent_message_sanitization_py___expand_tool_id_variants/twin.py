'''twin for batch95:_expand_tool_id_variants.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'session_rules/turns.py'
    PY_FN = '_expand_tool_id_variants'
    C_FN = 'ms95_expand_variants_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from session_rules.turns import _expand_tool_id_variants as _f
        import json as _j
        return _j.dumps(sorted(_f(tuple(fx.get('values') or []))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
