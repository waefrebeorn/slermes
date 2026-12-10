'''twin for batch347:should_defer_preflight_to_real_usage.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'should_defer_preflight_to_real_usage'
    C_FN = 'cc347_should_defer_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Self(mod.ContextCompressor):
            @property
            def threshold_tokens(self):
                return int(fx.get('threshold') or 0)
        _self = _Self.__new__(_Self)
        _self.awaiting_real_usage_after_compression = bool(fx.get('awaiting'))
        _self.last_real_prompt_tokens = int(fx.get('last_real') or 0)
        _self._provider_omits_usage = bool(fx.get('provider_omits'))
        return str(_self.should_defer_preflight_to_real_usage(int(fx.get('rough_tokens') or 0)))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
