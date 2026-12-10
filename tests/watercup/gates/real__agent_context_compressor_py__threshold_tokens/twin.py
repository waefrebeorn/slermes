'''twin for batch346:threshold_tokens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'threshold_tokens'
    C_FN = 'cc346_threshold_tokens_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _calls = []
        class _Self(mod.ContextCompressor):
            @property
            def context_length(self):
                return int(fx.get('ctx_value') or 0)
            def _compute_threshold_tokens(self, ctx, pct, max_tokens):
                _calls.append('compute')
                return int(fx.get('computed') or 0)
            def _apply_threshold_tokens_cap(self):
                _calls.append('cap')
                self._threshold_tokens = int(fx.get('capped') if fx.get('capped') is not None else fx.get('computed') or 0)
        _self = _Self.__new__(_Self)
        _self._threshold_tokens = fx.get('cached')
        _self.threshold_percent = float(fx.get('threshold_percent') or 0)
        _self.max_tokens = fx.get('max_tokens')
        _r = _self.threshold_tokens
        import json as _jj2
        return f"{_r}|{_jj2.dumps(_calls)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
