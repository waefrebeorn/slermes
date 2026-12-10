'''twin for batch95:coalesce_tool_call_id.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'session_rules/turns.py'
    PY_FN = 'coalesce_tool_call_id'
    C_FN = 'ms95_coalesce_id_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from session_rules.turns import coalesce_tool_call_id as _f
        import copy as _copy
        return _f(_copy.deepcopy(fx.get('tc') or {}))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
