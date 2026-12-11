'''twin for batch411:_record_ineffective_compression_verdict.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_record_ineffective_compression_verdict'
    C_FN = 'cc411_record_verdict_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _persisted = []
        class _Sub(mod.ContextCompressor):
            def _persist_ineffective_compression_count(self):
                _persisted.append(True)
        _self = _Sub.__new__(_Sub)
        _self._ineffective_compression_count = int(fx.get('current') or 0)
        _self._record_ineffective_compression_verdict(int(fx.get('count') or 0))
        return f"{_self._ineffective_compression_count}|{str(bool(_persisted))}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
