'''twin for batch341:_compute_threshold_tokens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_compute_threshold_tokens'
    C_FN = 'cc341_compute_threshold_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, 'MINIMUM_CONTEXT_LENGTH', None)
        _o2 = getattr(mod.ContextCompressor, '_MIN_CTX_TRIGGER_RATIO', None)
        if _o1 is not None:
            mod.MINIMUM_CONTEXT_LENGTH = int(fx.get('minimum') or 0)
        if _o2 is not None:
            mod.ContextCompressor._MIN_CTX_TRIGGER_RATIO = float(fx.get('trigger_ratio') or 0)
        try:
            return str(mod.ContextCompressor._compute_threshold_tokens(int(fx.get('context_length') or 0), float(fx.get('threshold_percent') or 0), fx.get('max_tokens')))
        finally:
            if _o1 is not None:
                mod.MINIMUM_CONTEXT_LENGTH = _o1
            if _o2 is not None:
                mod.ContextCompressor._MIN_CTX_TRIGGER_RATIO = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
