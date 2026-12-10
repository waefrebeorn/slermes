'''twin for batch341:_effective_threshold_percent.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_effective_threshold_percent'
    C_FN = 'cc341_effective_percent_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_SMALL_CTX_WINDOW_LIMIT', None)
        _o2 = getattr(mod, '_SMALL_CTX_THRESHOLD_PERCENT', None)
        if _o1 is not None:
            mod._SMALL_CTX_WINDOW_LIMIT = int(fx.get('window_limit') or 0)
        if _o2 is not None:
            mod._SMALL_CTX_THRESHOLD_PERCENT = float(fx.get('small_pct') or 0)
        try:
            return str(mod.ContextCompressor._effective_threshold_percent(int(fx.get('context_length') or 0), float(fx.get('threshold_percent') or 0)))
        finally:
            if _o1 is not None:
                mod._SMALL_CTX_WINDOW_LIMIT = _o1
            if _o2 is not None:
                mod._SMALL_CTX_THRESHOLD_PERCENT = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
