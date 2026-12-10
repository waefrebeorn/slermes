'''twin for batch351:_persist_fallback_compression_streak.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_persist_fallback_compression_streak'
    C_FN = 'cc351_persist_fallback_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _calls = []
        class _Self(mod.ContextCompressor):
            def _durable_write(self, op, label, value):
                _calls.append(value)
        _self = _Self.__new__(_Self)
        _self._fallback_compression_streak = int(fx.get('streak') or 0)
        _self._persist_fallback_compression_streak()
        return f"{fx.get('streak')}|{bool(_calls)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
