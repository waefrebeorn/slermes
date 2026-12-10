'''twin for batch347:rollback_interrupted_preflight_display_tokens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'rollback_interrupted_preflight_display_tokens'
    C_FN = 'cc347_rollback_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Self(mod.ContextCompressor):
            pass
        _self = _Self.__new__(_Self)
        _self.awaiting_real_usage_after_compression = bool(fx.get('awaiting'))
        _self.last_prompt_tokens = int(fx.get('last_prompt_tokens') or 0)
        _self.rollback_interrupted_preflight_display_tokens(int(fx.get('snapshot') or 0))
        return str(_self.last_prompt_tokens)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
