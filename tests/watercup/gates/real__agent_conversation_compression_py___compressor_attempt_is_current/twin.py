'''twin for batch151:_compressor_attempt_is_current.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_compressor_attempt_is_current'
    C_FN = 'cc151_attempt_current_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _comp = _types.SimpleNamespace(_compression_attempt_generation=fx.get('current'))
        return str(mod._compressor_attempt_is_current(_comp, fx.get('generation')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
