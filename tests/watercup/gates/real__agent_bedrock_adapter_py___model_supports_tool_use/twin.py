'''twin for batch198:_model_supports_tool_use.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = '_model_supports_tool_use'
    C_FN = 'cc198_supports_tool_use_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._NON_TOOL_CALLING_PATTERNS
        mod._NON_TOOL_CALLING_PATTERNS = tuple(fx.get('patterns') or [])
        try:
            return str(mod._model_supports_tool_use(fx.get('model_id')))
        finally:
            mod._NON_TOOL_CALLING_PATTERNS = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
