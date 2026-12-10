'''twin for batch346:max_summary_tokens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'max_summary_tokens'
    C_FN = 'cc346_max_summary_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_SUMMARY_TOKENS_CEILING', None)
        if _o1 is not None:
            mod._SUMMARY_TOKENS_CEILING = int(fx.get('ceiling') or 0)
        class _Self(mod.ContextCompressor):
            @property
            def context_length(self):
                return int(fx.get('context_length') or 0)
        _self = _Self.__new__(_Self)
        _self._max_summary_tokens = fx.get('cached')
        try:
            return str(_self.max_summary_tokens)
        finally:
            if _o1 is not None:
                mod._SUMMARY_TOKENS_CEILING = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
