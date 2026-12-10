'''twin for batch356:resolve_model_threshold.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'resolve_model_threshold'
    C_FN = 'cc356_resolve_threshold_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        return str(mod.resolve_model_threshold(fx.get('model') or '', fx.get('thresholds'), float(fx.get('default') or 0), fx.get('provider') or ''))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
