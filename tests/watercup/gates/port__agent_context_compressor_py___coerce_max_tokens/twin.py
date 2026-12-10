'''twin for batch342:_coerce_max_tokens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_coerce_max_tokens'
    C_FN = 'cc342_coerce_max_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _v = fx.get('value')
        if fx.get('bad'):
            _v = 'not-a-number'
        _r = mod.ContextCompressor._coerce_max_tokens(_v)
        return str(_r) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
