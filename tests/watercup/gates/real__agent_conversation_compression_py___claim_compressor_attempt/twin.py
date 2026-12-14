'''twin for batch152:_claim_compressor_attempt.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_claim_compressor_attempt'
    C_FN = 'cc152_claim_attempt_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        if fx.get('frozen'):
            class _Frozen:
                # a frozen compressor accepts its initial value but RAISES on the
                # later assignment, which is what makes the reference return 0
                __slots__ = ('_compression_attempt_generation',)
                def __setattr__(self, _k, _v):
                    raise AttributeError(_k)
            _comp = _Frozen()
            object.__setattr__(_comp, '_compression_attempt_generation', fx.get('current'))
        else:
            _comp = _types.SimpleNamespace(_compression_attempt_generation=fx.get('current'))
        _gen = mod._claim_compressor_attempt(_comp)
        return f"{_gen}|{getattr(_comp, '_compression_attempt_generation', None)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
