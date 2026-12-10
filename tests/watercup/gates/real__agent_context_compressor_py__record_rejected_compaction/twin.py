'''twin for batch357:record_rejected_compaction.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'record_rejected_compaction'
    C_FN = 'cc357_record_rejected_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _calls = []
        class _Self(mod.ContextCompressor):
            def _record_ineffective_compression_verdict(self, count):
                _calls.append(['record_verdict', str(count)])
                self._ineffective_compression_count = count
        _self = _Self.__new__(_Self)
        _self._ineffective_compression_count = int(fx.get('ineffective') or 0)
        _self.quiet_mode = True
        _self.record_rejected_compaction()
        return f"{_self._ineffective_compression_count}|{_j.dumps(_calls)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
